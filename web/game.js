"use strict";

const canvas = document.getElementById("game");
const ctx = canvas.getContext("2d");
const statusEl = document.getElementById("status");
const scoreP1 = document.getElementById("score-p1");
const scoreP2 = document.getElementById("score-p2");

let gameState = null;

// Two connections: one per player, both from this single window
const players = [
    { ws: null, id: -1, ready: false },
    { ws: null, id: -1, ready: false },
];

// ── WebSocket ──────────────────────────────────────────────

function connectPlayer(index) {
    const proto = location.protocol === "https:" ? "wss:" : "ws:";
    const ws = new WebSocket(`${proto}//${location.host}/ws`);
    const p = players[index];
    p.ws = ws;

    ws.onopen = () => updateStatus();

    ws.onmessage = (event) => {
        const msg = JSON.parse(event.data);
        handleMessage(index, msg);
    };

    ws.onclose = () => {
        p.ready = false;
        updateStatus();
    };

    ws.onerror = () => {
        p.ready = false;
    };
}

function handleMessage(index, msg) {
    const p = players[index];

    switch (msg.type) {
        case "welcome":
            p.id = msg.player_id;
            p.ready = true;
            updateStatus();
            break;

        case "waiting":
            updateStatus();
            break;

        case "game_start":
            statusEl.textContent = "Game on!";
            break;

        case "state":
            gameState = msg;
            scoreP1.textContent = msg.players[0].score;
            scoreP2.textContent = msg.players[1].score;
            if (!msg.playing && msg.winner >= 0) {
                statusEl.textContent =
                    `Game Over — Player ${msg.winner + 1} wins!`;
            } else if (msg.playing) {
                statusEl.textContent = "Playing — local mode";
            }
            break;

        case "game_over":
            statusEl.textContent =
                `Game Over — Player ${msg.winner + 1} wins!`;
            break;
    }
}

function updateStatus() {
    const p1 = players[0];
    const p2 = players[1];

    if (p1.ready && p2.ready) {
        statusEl.textContent = "Both players connected. Game starting...";
    } else if (p1.ready) {
        statusEl.textContent = "Player 1 connected. Connecting Player 2...";
    } else {
        statusEl.textContent = "Connecting...";
    }
}

function sendInput(playerIndex, action, pressed) {
    const ws = players[playerIndex].ws;
    if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ type: "input", action, pressed }));
    }
}

// ── Input ──────────────────────────────────────────────────
// W/S → Player 1 (index 0), Arrow keys → Player 2 (index 1)

const keyBindings = {
    w:         { player: 0, action: "move_up" },
    s:         { player: 0, action: "move_down" },
    ArrowUp:   { player: 1, action: "move_up" },
    ArrowDown: { player: 1, action: "move_down" },
};

const pressedKeys = new Set();

document.addEventListener("keydown", (e) => {
    const binding = keyBindings[e.key];
    if (binding && !pressedKeys.has(e.key)) {
        e.preventDefault();
        pressedKeys.add(e.key);
        sendInput(binding.player, binding.action, true);
    }
});

document.addEventListener("keyup", (e) => {
    const binding = keyBindings[e.key];
    if (binding) {
        e.preventDefault();
        pressedKeys.delete(e.key);
        sendInput(binding.player, binding.action, false);
    }
});

// ── Rendering ──────────────────────────────────────────────

const COLORS = {
    paddle1: "#4fc3f7",
    paddle2: "#ef5350",
    ball:    "#ffffff",
    center:  "#333333",
    text:    "#555555",
};

function render() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);

    // Center dashed line
    ctx.save();
    ctx.setLineDash([10, 10]);
    ctx.strokeStyle = COLORS.center;
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(canvas.width / 2, 0);
    ctx.lineTo(canvas.width / 2, canvas.height);
    ctx.stroke();
    ctx.restore();

    if (!gameState) {
        ctx.fillStyle = COLORS.text;
        ctx.font = "24px 'Courier New', monospace";
        ctx.textAlign = "center";
        ctx.fillText(
            "Waiting for connection...",
            canvas.width / 2,
            canvas.height / 2
        );
        requestAnimationFrame(render);
        return;
    }

    const { players: pl, ball, paddle_size, ball_size } = gameState;
    const colors = [COLORS.paddle1, COLORS.paddle2];

    // Paddles
    pl.forEach((p, i) => {
        ctx.save();
        ctx.fillStyle = colors[i];
        ctx.shadowColor = colors[i];
        ctx.shadowBlur = 15;
        ctx.fillRect(p.x, p.y, paddle_size.w, paddle_size.h);
        ctx.restore();
    });

    // Ball
    ctx.save();
    ctx.fillStyle = COLORS.ball;
    ctx.shadowColor = COLORS.ball;
    ctx.shadowBlur = 12;
    ctx.fillRect(ball.x, ball.y, ball_size, ball_size);
    ctx.restore();

    requestAnimationFrame(render);
}

// ── Boot ───────────────────────────────────────────────────

connectPlayer(0);
connectPlayer(1);
requestAnimationFrame(render);
