#include "server/listener.hpp"
#include "game/game_engine.hpp"

#include <boost/asio.hpp>

#include <iostream>
#include <string>
#include <cstdlib>

namespace asio = boost::asio;
using tcp = asio::ip::tcp;

int main(int argc, char* argv[]) {
    std::string doc_root = DEFAULT_WEB_ROOT;
    unsigned short port = 8080;

    if (argc >= 2) doc_root = argv[1];
    if (argc >= 3) port = static_cast<unsigned short>(std::atoi(argv[2]));

    asio::io_context ioc{1};

    auto engine = std::make_shared<game::GameEngine>(ioc);

    auto listener = std::make_shared<server::Listener>(
        ioc,
        tcp::endpoint{asio::ip::make_address("0.0.0.0"), port},
        engine,
        doc_root);
    listener->run();

    std::cout << "Game server running at http://localhost:" << port << "\n";
    std::cout << "Open two browser tabs to start playing!\n";

    ioc.run();

    return 0;
}
