#pragma once

#include "../game/game_engine.hpp"
#include "../protocol/messages.hpp"

#include <boost/beast.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>
#include <nlohmann/json.hpp>

#include <memory>
#include <queue>
#include <string>
#include <iostream>

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace asio = boost::asio;
using tcp = asio::ip::tcp;

namespace server {

class WsSession
    : public std::enable_shared_from_this<WsSession>
    , public game::PlayerConnection {
public:
    WsSession(beast::tcp_stream&& stream,
              std::shared_ptr<game::GameEngine> engine)
        : ws_(std::move(stream))
        , engine_(std::move(engine)) {}

    void run(http::request<http::string_body> req) {
        ws_.set_option(
            websocket::stream_base::timeout::suggested(beast::role_type::server));
        ws_.set_option(websocket::stream_base::decorator(
            [](websocket::response_type& res) {
                res.set(http::field::server, "GameServer");
            }));

        ws_.async_accept(req,
            beast::bind_front_handler(&WsSession::on_accept, shared_from_this()));
    }

    void send(const std::string& msg) override {
        asio::post(ws_.get_executor(),
            beast::bind_front_handler(&WsSession::queue_write, shared_from_this(), msg));
    }

private:
    void on_accept(beast::error_code ec) {
        if (ec) {
            std::cerr << "ws accept: " << ec.message() << "\n";
            return;
        }

        player_id_ = engine_->add_player(shared_from_this());
        if (player_id_ < 0) {
            ws_.async_close(websocket::close_code::try_again_later,
                [](beast::error_code) {});
            return;
        }

        do_read();
    }

    void do_read() {
        ws_.async_read(buffer_,
            beast::bind_front_handler(&WsSession::on_read, shared_from_this()));
    }

    void on_read(beast::error_code ec, std::size_t /*bytes_transferred*/) {
        if (ec) {
            if (ec != websocket::error::closed) {
                std::cerr << "ws read: " << ec.message() << "\n";
            }
            engine_->remove_player(player_id_);
            return;
        }

        try {
            auto text = beast::buffers_to_string(buffer_.data());
            auto j = nlohmann::json::parse(text);

            if (j.at("type").get<std::string>() == "input") {
                engine_->on_input(player_id_, protocol::parse_input(j));
            }
        } catch (const std::exception& e) {
            std::cerr << "ws parse: " << e.what() << "\n";
        }

        buffer_.consume(buffer_.size());
        do_read();
    }

    void queue_write(std::string msg) {
        write_queue_.push(std::move(msg));
        if (write_queue_.size() > 1) return;
        do_write();
    }

    void do_write() {
        ws_.text(true);
        ws_.async_write(asio::buffer(write_queue_.front()),
            beast::bind_front_handler(&WsSession::on_write, shared_from_this()));
    }

    void on_write(beast::error_code ec, std::size_t /*bytes_transferred*/) {
        if (ec) {
            std::cerr << "ws write: " << ec.message() << "\n";
            return;
        }
        write_queue_.pop();
        if (!write_queue_.empty()) {
            do_write();
        }
    }

    websocket::stream<beast::tcp_stream> ws_;
    std::shared_ptr<game::GameEngine> engine_;
    beast::flat_buffer buffer_;
    std::queue<std::string> write_queue_;
    int player_id_ = -1;
};

} // namespace server
