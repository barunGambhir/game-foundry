#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace protocol {

using json = nlohmann::json;

inline json make_welcome(int player_id) {
    return {{"type", "welcome"}, {"player_id", player_id}};
}

inline json make_waiting() {
    return {{"type", "waiting"}, {"message", "Waiting for opponent..."}};
}

inline json make_game_start() {
    return {{"type", "game_start"}};
}

inline json make_game_over(int winner) {
    return {{"type", "game_over"}, {"winner", winner}};
}

struct InputMessage {
    std::string action;
    bool pressed = false;
};

inline InputMessage parse_input(const json& j) {
    InputMessage msg;
    msg.action = j.at("action").get<std::string>();
    msg.pressed = j.at("pressed").get<bool>();
    return msg;
}

} // namespace protocol
