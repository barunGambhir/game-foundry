#pragma once

#include "game_state.hpp"
#include <algorithm>
#include <cmath>

namespace game {

inline void update_physics(GameState& state, double dt) {
    if (!state.playing) return;

    for (auto& p : state.players) {
        if (p.moving_up) {
            p.y -= GameState::PADDLE_SPEED * dt;
        }
        if (p.moving_down) {
            p.y += GameState::PADDLE_SPEED * dt;
        }
        p.y = std::clamp(p.y, 0.0, GameState::FIELD_H - GameState::PADDLE_H);
    }

    state.ball.x += state.ball.vx * dt;
    state.ball.y += state.ball.vy * dt;

    // Wall collisions (top / bottom)
    if (state.ball.y <= 0.0) {
        state.ball.y = 0.0;
        state.ball.vy = std::abs(state.ball.vy);
    }
    if (state.ball.y + GameState::BALL_SIZE >= GameState::FIELD_H) {
        state.ball.y = GameState::FIELD_H - GameState::BALL_SIZE;
        state.ball.vy = -std::abs(state.ball.vy);
    }

    // Paddle collisions (AABB)
    for (int i = 0; i < 2; ++i) {
        const auto& p = state.players[i];
        bool overlap =
            state.ball.x < p.x + GameState::PADDLE_W &&
            state.ball.x + GameState::BALL_SIZE > p.x &&
            state.ball.y < p.y + GameState::PADDLE_H &&
            state.ball.y + GameState::BALL_SIZE > p.y;

        if (!overlap) continue;

        if (i == 0) {
            state.ball.x = p.x + GameState::PADDLE_W;
            state.ball.vx = std::abs(state.ball.vx);
        } else {
            state.ball.x = p.x - GameState::BALL_SIZE;
            state.ball.vx = -std::abs(state.ball.vx);
        }

        // Vary bounce angle based on hit position along paddle
        double paddle_center = p.y + GameState::PADDLE_H / 2.0;
        double ball_center = state.ball.y + GameState::BALL_SIZE / 2.0;
        double offset = (ball_center - paddle_center) / (GameState::PADDLE_H / 2.0);
        state.ball.vy = offset * GameState::INITIAL_BALL_SPEED;

        state.ball.vx *= 1.05;
        break;
    }

    // Scoring (ball exits left or right)
    if (state.ball.x + GameState::BALL_SIZE < 0.0) {
        state.players[1].score++;
        if (state.players[1].score >= GameState::WIN_SCORE) {
            state.winner = 1;
            state.playing = false;
        } else {
            state.reset_ball();
        }
    } else if (state.ball.x > GameState::FIELD_W) {
        state.players[0].score++;
        if (state.players[0].score >= GameState::WIN_SCORE) {
            state.winner = 0;
            state.playing = false;
        } else {
            state.reset_ball();
        }
    }
}

} // namespace game
