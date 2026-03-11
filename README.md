# Game 1 - Pong

A real-time 2-player Pong game with a C++20 server and browser-based frontend.

## Architecture

- **C++ server** (Boost.Beast + Boost.Asio) — runs authoritative game logic at 60 Hz, serves static files, and handles WebSocket connections
- **Browser frontend** (HTML5 Canvas + vanilla JS) — renders game state and sends player input over WebSocket

## Prerequisites

- CMake 3.20+
- C++20 compiler (Clang 15+ / GCC 12+)
- Boost 1.80+ (`brew install boost`)
- nlohmann/json (`brew install nlohmann-json`)

## Build & Run

```bash
mkdir build && cd build
cmake ..
cmake --build .
./game-server
```

Open two browser tabs to http://localhost:8080 and play.

## Controls

| Player   | Up    | Down  |
|----------|-------|-------|
| Player 1 | `W`   | `S`   |
| Player 2 | `↑`   | `↓`   |

First to 5 points wins.

## Command-Line Options

```
./game-server [web-root] [port]
```

- `web-root` — path to the `web/` directory (defaults to the source tree's `web/`)
- `port` — listening port (default: 8080)
