#pragma once

#include "ws_session.hpp"
#include "../game/game_engine.hpp"

#include <boost/beast.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>

#include <memory>
#include <string>
#include <iostream>

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace asio = boost::asio;
using tcp = asio::ip::tcp;

namespace server {

namespace detail {

inline beast::string_view mime_type(beast::string_view path) {
    using beast::iequals;
    auto const ext = [&path] {
        auto const pos = path.rfind(".");
        if (pos == beast::string_view::npos)
            return beast::string_view{};
        return path.substr(pos);
    }();
    if (iequals(ext, ".html")) return "text/html";
    if (iequals(ext, ".css"))  return "text/css";
    if (iequals(ext, ".js"))   return "application/javascript";
    if (iequals(ext, ".json")) return "application/json";
    if (iequals(ext, ".png"))  return "image/png";
    if (iequals(ext, ".jpg"))  return "image/jpeg";
    if (iequals(ext, ".svg"))  return "image/svg+xml";
    if (iequals(ext, ".ico"))  return "image/x-icon";
    return "application/octet-stream";
}

} // namespace detail

class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
    HttpSession(tcp::socket&& socket,
                std::shared_ptr<game::GameEngine> engine,
                std::string doc_root)
        : stream_(std::move(socket))
        , engine_(std::move(engine))
        , doc_root_(std::move(doc_root)) {}

    void run() {
        do_read();
    }

private:
    void do_read() {
        req_ = {};
        stream_.expires_after(std::chrono::seconds(30));
        http::async_read(stream_, buffer_, req_,
            beast::bind_front_handler(&HttpSession::on_read, shared_from_this()));
    }

    void on_read(beast::error_code ec, std::size_t /*bytes_transferred*/) {
        if (ec) {
            if (ec != http::error::end_of_stream)
                std::cerr << "http read: " << ec.message() << "\n";
            return;
        }

        if (websocket::is_upgrade(req_)) {
            auto session = std::make_shared<WsSession>(
                std::move(stream_), engine_);
            session->run(std::move(req_));
            return;
        }

        handle_request();
    }

    void handle_request() {
        auto target = req_.target();

        if (target.empty() || target[0] != '/' ||
            target.find("..") != std::string::npos) {
            return send_error(http::status::bad_request, "Invalid path");
        }

        std::string path = doc_root_;
        path.append(std::string(target));
        if (path.back() == '/') path.append("index.html");

        beast::error_code ec;
        http::file_body::value_type body;
        body.open(path.c_str(), beast::file_mode::scan, ec);

        if (ec == beast::errc::no_such_file_or_directory) {
            return send_error(http::status::not_found, "Not found");
        }
        if (ec) {
            return send_error(http::status::internal_server_error, ec.message());
        }

        auto const size = body.size();
        auto res = std::make_shared<http::response<http::file_body>>(
            std::piecewise_construct,
            std::make_tuple(std::move(body)),
            std::make_tuple(http::status::ok, req_.version()));

        res->set(http::field::server, "GameServer");
        res->set(http::field::content_type, detail::mime_type(path));
        res->content_length(size);
        res->keep_alive(req_.keep_alive());

        auto self = shared_from_this();
        http::async_write(stream_, *res,
            [self, res](beast::error_code wec, std::size_t) {
                if (wec) {
                    std::cerr << "http write: " << wec.message() << "\n";
                    return;
                }
                if (self->req_.keep_alive()) {
                    self->do_read();
                } else {
                    beast::error_code sec;
                    self->stream_.socket().shutdown(
                        tcp::socket::shutdown_send, sec);
                }
            });
    }

    void send_error(http::status status, beast::string_view message) {
        auto res = std::make_shared<http::response<http::string_body>>(
            status, req_.version());
        res->set(http::field::server, "GameServer");
        res->set(http::field::content_type, "text/plain");
        res->body() = std::string(message);
        res->prepare_payload();
        res->keep_alive(req_.keep_alive());

        auto self = shared_from_this();
        http::async_write(stream_, *res,
            [self, res](beast::error_code ec, std::size_t) {
                if (ec) return;
                if (!self->req_.keep_alive()) {
                    beast::error_code sec;
                    self->stream_.socket().shutdown(
                        tcp::socket::shutdown_send, sec);
                }
            });
    }

    beast::tcp_stream stream_;
    std::shared_ptr<game::GameEngine> engine_;
    std::string doc_root_;
    beast::flat_buffer buffer_;
    http::request<http::string_body> req_;
};

} // namespace server
