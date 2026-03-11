#pragma once

#include "game_state.hpp"
#include "physics.hpp"
#include "../protocol/messages.hpp"

#include <boost/asio.hpp>
#include <memory>
#include <array>
#include <chrono>
#include <iostream>
#include <string>

namespace asio = boost::asio;

namespace game {

// Interface for sending messages to a connected player
class PlayerConnection {
public:
    virtual ~PlayerConnection() = default;
    virtual void send(const std::string& msg) = 0;
};

class GameEngine : public std::enable_shared_from_this<GameEngine> {
public:
    explicit GameEngine(asio::io_context& ioc)
        : timer_(ioc)
        , strand_(asio::make_strand(ioc)) {}

    // Returns assigned player id (0 or 1), or -1 if full
    int add_player(std::shared_ptr<PlayerConnection> conn) {
        for (int i = 0; i < 2; ++i) {
            if (!players_[i]) {
                players_[i] = std::move(conn);
                players_[i]->send(protocol::make_welcome(i).dump());

                if (players_[0] && players_[1]) {
                    start_game();
                } else {
                    players_[i]->send(protocol::make_waiting().dump());
                }
                return i;
            }
        }
        return -1;
    }

    void remove_player(int id) {
        if (id < 0 || id > 1) return;
        players_[id].reset();

        if (state_.playing) {
            state_.playing = false;
            state_.winner = 1 - id;
            broadcast(state_.to_json().dump());
            broadcast(protocol::make_game_over(state_.winner).dump());
        }
    }

    void on_input(int player_id, const protocol::InputMessage& input) {
        if (player_id < 0 || player_id > 1) return;
        auto& p = state_.players[player_id];

        if (input.action == "move_up") {
            p.moving_up = input.pressed;
        } else if (input.action == "move_down") {
            p.moving_down = input.pressed;
        }
    }

private:
    void start_game() {
        state_.reset();
        state_.playing = true;
        broadcast(protocol::make_game_start().dump());
        last_tick_ = std::chrono::steady_clock::now();
        schedule_tick();
    }

    void schedule_tick() {
        timer_.expires_after(std::chrono::milliseconds(16));
        timer_.async_wait(asio::bind_executor(strand_,
            [self = shared_from_this()](boost::system::error_code ec) {
                if (!ec) self->tick();
            }));
    }

    void tick() {
        auto now = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(now - last_tick_).count();
        last_tick_ = now;

        dt = std::min(dt, 0.05); // cap delta to avoid spiral of death
        update_physics(state_, dt);
        state_.tick++;
        broadcast(state_.to_json().dump());

        if (state_.playing) {
            schedule_tick();
        } else if (state_.winner >= 0) {
            broadcast(protocol::make_game_over(state_.winner).dump());
        }
    }

    void broadcast(const std::string& msg) {
        for (auto& p : players_) {
            if (p) p->send(msg);
        }
    }

    GameState state_;
    asio::steady_timer timer_;
    asio::strand<asio::io_context::executor_type> strand_;
    std::array<std::shared_ptr<PlayerConnection>, 2> players_;
    std::chrono::steady_clock::time_point last_tick_;
};

} // namespace game
