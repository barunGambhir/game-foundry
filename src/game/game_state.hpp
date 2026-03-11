#pragma once

#include <nlohmann/json.hpp>
#include <array>
#include <cmath>

namespace game {

using json = nlohmann::json;

struct Paddle {
    double x = 0.0;
    double y = 0.0;
    int score = 0;
    bool moving_up = false;
    bool moving_down = false;
};

struct Ball {
    double x = 0.0;
    double y = 0.0;
    double vx = 0.0;
    double vy = 0.0;
};

struct GameState {
    static constexpr double FIELD_W = 800.0;
    static constexpr double FIELD_H = 600.0;
    static constexpr double PADDLE_W = 15.0;
    static constexpr double PADDLE_H = 100.0;
    static constexpr double PADDLE_MARGIN = 30.0;
    static constexpr double BALL_SIZE = 10.0;
    static constexpr double PADDLE_SPEED = 500.0;
    static constexpr double INITIAL_BALL_SPEED = 300.0;
    static constexpr int WIN_SCORE = 5;

    std::array<Paddle, 2> players{};
    Ball ball{};
    int tick = 0;
    bool playing = false;
    int winner = -1;

    void reset() {
        players[0] = {PADDLE_MARGIN, FIELD_H / 2 - PADDLE_H / 2, 0, false, false};
        players[1] = {FIELD_W - PADDLE_MARGIN - PADDLE_W, FIELD_H / 2 - PADDLE_H / 2, 0, false, false};
        reset_ball();
        tick = 0;
        playing = false;
        winner = -1;
    }

    void reset_ball() {
        ball.x = FIELD_W / 2 - BALL_SIZE / 2;
        ball.y = FIELD_H / 2 - BALL_SIZE / 2;
        double dir = (tick % 2 == 0) ? 1.0 : -1.0;
        ball.vx = INITIAL_BALL_SPEED * dir;
        ball.vy = INITIAL_BALL_SPEED * 0.5 * ((tick % 3 == 0) ? -1.0 : 1.0);
    }

    [[nodiscard]] json to_json() const {
        json j;
        j["type"] = "state";
        j["tick"] = tick;
        j["playing"] = playing;
        j["winner"] = winner;
        j["field"] = {{"w", FIELD_W}, {"h", FIELD_H}};
        j["paddle_size"] = {{"w", PADDLE_W}, {"h", PADDLE_H}};
        j["ball_size"] = BALL_SIZE;

        auto& jp = j["players"];
        jp = json::array();
        for (int i = 0; i < 2; ++i) {
            jp.push_back({
                {"id", i},
                {"x", players[i].x},
                {"y", players[i].y},
                {"score", players[i].score}
            });
        }

        j["ball"] = {
            {"x", ball.x},
            {"y", ball.y},
            {"vx", ball.vx},
            {"vy", ball.vy}
        };

        return j;
    }
};

} // namespace game
