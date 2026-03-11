#pragma once

#include "http_session.hpp"
#include "../game/game_engine.hpp"

#include <boost/beast.hpp>
#include <boost/asio.hpp>

#include <memory>
#include <string>
#include <iostream>

namespace beast = boost::beast;
namespace asio = boost::asio;
using tcp = asio::ip::tcp;

namespace server {

class Listener : public std::enable_shared_from_this<Listener> {
public:
    Listener(asio::io_context& ioc,
             tcp::endpoint endpoint,
             std::shared_ptr<game::GameEngine> engine,
             std::string doc_root)
        : ioc_(ioc)
        , acceptor_(asio::make_strand(ioc))
        , engine_(std::move(engine))
        , doc_root_(std::move(doc_root))
    {
        beast::error_code ec;

        acceptor_.open(endpoint.protocol(), ec);
        if (ec) { fail(ec, "open"); return; }

        acceptor_.set_option(asio::socket_base::reuse_address(true), ec);
        if (ec) { close_and_fail(ec, "set_option"); return; }

        acceptor_.bind(endpoint, ec);
        if (ec) { close_and_fail(ec, "bind"); return; }

        acceptor_.listen(asio::socket_base::max_listen_connections, ec);
        if (ec) { close_and_fail(ec, "listen"); return; }

        ready_ = true;
    }

    void run() {
        if (!ready_) return;
        do_accept();
    }

private:
    void do_accept() {
        acceptor_.async_accept(
            beast::bind_front_handler(&Listener::on_accept, shared_from_this()));
    }

    void on_accept(beast::error_code ec, tcp::socket socket) {
        if (ec) {
            fail(ec, "accept");
            return;
        }
        std::make_shared<HttpSession>(
            std::move(socket), engine_, doc_root_)->run();
        do_accept();
    }

    void close_and_fail(beast::error_code ec, const char* what) {
        fail(ec, what);
        acceptor_.close();
        ready_ = false;
    }

    static void fail(beast::error_code ec, const char* what) {
        std::cerr << what << ": " << ec.message() << "\n";
    }

    asio::io_context& ioc_;
    tcp::acceptor acceptor_;
    std::shared_ptr<game::GameEngine> engine_;
    std::string doc_root_;
    bool ready_ = false;
};

} // namespace server
