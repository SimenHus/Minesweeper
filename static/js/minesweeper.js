"use strict";

// ------------------------------------------------------
// FRONTEND STATE
// The server owns the real game state.
// This state only stores the most recently received view.
// ------------------------------------------------------

const state = {
    rows: 16,
    cols: 16,
    mines: 40,
    remainingFlags: 40,
    elapsedSeconds: 0,
    status: "waiting",
    cells: [],
};

const $ = (id) => document.getElementById(id);

const boardEl = $("board");
const sizeEl = $("boardSize");
const minesEl = $("mineCount");
const newGameEl = $("newGame");
const revealAllEl = $("revealAll");
const messageEl = $("gameMessage");

// ------------------------------------------------------
// BOARD GENERATION
// Creates the visual grid. It does NOT place mines.
// ------------------------------------------------------

function createEmptyBoard(rows, cols) {
    return Array.from({ length: rows }, () =>
        Array.from({ length: cols }, () => ({
            revealed: false,
            flagged: false,
            adjacent: 0,
            mine: false
        }))
    );
}

function buildBoard(rows, cols) {
    state.rows = rows;
    state.cols = cols;

    boardEl.replaceChildren();
    boardEl.style.gridTemplateColumns = `repeat(${cols}, minmax(0, 1fr))`;
    boardEl.setAttribute("aria-rowcount", rows);
    boardEl.setAttribute("aria-colcount", cols);

    const fragment = document.createDocumentFragment();

    for (let row = 0; row < rows; row++) {
        for (let col = 0; col < cols; col++) {
            const cell = document.createElement("button");

            cell.type = "button";
            cell.className = "cell";
            cell.dataset.row = row;
            cell.dataset.col = col;
            cell.setAttribute("aria-label", `Row ${row}, column ${col}, hidden`);


            cell.addEventListener("click", () => {
                const currentCell = state.cells[row]?.[col];

                if (currentCell?.revealed) {
                    sendAction("chord", row, col);
                } else {
                    sendAction("reveal", row, col);
                }
            });


            cell.addEventListener("contextmenu", (event) => {
                event.preventDefault();
                sendAction("flag", row, col);
            });

            fragment.appendChild(cell);
        }
    }

    boardEl.appendChild(fragment);
    state.cells = createEmptyBoard(rows, cols);
    renderBoard();
}


// ------------------------------------------------------
// FRONTEND -> BACKEND API
// All gameplay actions go through this function.
// ------------------------------------------------------


function sendAction(action, row, col) {

    if (state.status === "won" || state.status === "lost") return;

    window.connection.send(
        "action",
        {
            action: action,
            row: row,
            col: col
        }
    );
}

function startNewGame() {
    const rows = Number(sizeEl.value);
    const cols = rows;
    const mines = Number(minesEl.value);

    if (mines >= rows * cols) {
        setMessage("Too many mines for this board size.", "error");
        return;
    }

    window.connection.send(
        "new_game",
        {
            rows: rows,
            cols: cols,
            mines: mines
        }
    );

    // Build the requested visual grid immediately.
    // The server's board_state response becomes authoritative.
    buildBoard(rows, cols);
    state.mines = mines;
    state.remainingFlags = mines;
    state.elapsedSeconds = 0;
    state.status = "playing";

    updateStats();
    setGameState("Starting...");
    setMessage("Waiting for the server to initialize the board.");
}

// ------------------------------------------------------
// BACKEND -> FRONTEND API
// ------------------------------------------------------


export function gameOverMessage(message) {
    if (message.board) {
        applyBoardState(message.board);
    }

    state.status = message.won ? "won" : "lost";
    setGameState(message.won ? "You won! 🎉" : "Game over 💥");
    setMessage(
        message.won
            ? "Congratulations! You cleared the board."
            : "You hit a mine. Try another game.",
        message.won ? "success" : "error"
    );
}

export function errorMessage(message) {
    setMessage(message.message || "Server error.", "error");
}

export function boardMessage(message) {
    applyBoardState(message);
}

function applyBoardState(message) {
    const rows = Number(message.rows);
    const cols = Number(message.cols);

    if (!Number.isInteger(rows) || !Number.isInteger(cols) ||
        rows < 1 || cols < 1 || rows * cols > 10000) {
        console.error("Invalid board dimensions:", message);
        return;
    }

    if (!Array.isArray(message.cells) ||
        message.cells.length !== rows) {
        console.error("Invalid board data:", message);
        return;
    }

    for (const row of message.cells) {
        if (!Array.isArray(row) || row.length !== cols) {
            console.error("Invalid cell row:", row);
            return;
        }
    }

    const dimensionsChanged =
        state.rows !== rows || state.cols !== cols;

    if (dimensionsChanged) {
        buildBoard(rows, cols);
    }

    state.rows = rows;
    state.cols = cols;

    if (Number.isFinite(message.mines)) {
        state.mines = message.mines;
    }

    if (Number.isFinite(message.remaining_flags)) {
        state.remainingFlags = message.remaining_flags;
    }

    if (Number.isFinite(message.elapsed_seconds)) {
        state.elapsedSeconds = message.elapsed_seconds;
    }

    if (typeof message.status === "string") {
        state.status = message.status;
    }

    state.cells = message.cells.map(row =>
        row.map(cell => ({
            revealed: Boolean(cell.revealed),
            flagged: Boolean(cell.flagged),
            adjacent: Number.isFinite(cell.adjacent)
                ? cell.adjacent : 0,
            mine: Boolean(cell.mine)
        }))
    );

    renderBoard();
    updateStats();
    setGameState(formatGameState(state.status));

    if (state.status === "won" || state.status === "lost") {
        setMessage(
            state.status === "won" ? "Board cleared!" : "Game over.",
            state.status === "won" ? "success" : "error"
        );
    }
}

// ------------------------------------------------------
// BOARD RENDERING
// This function only displays the server's board state.
// ------------------------------------------------------

function renderBoard() {
    const buttons = boardEl.children;

    for (let row = 0; row < state.rows; row++) {
        for (let col = 0; col < state.cols; col++) {
            const cell = state.cells[row]?.[col];
            const button = buttons[row * state.cols + col];

            if (!cell || !button) continue;

            button.className = "cell";
            button.textContent = "";
            button.disabled =
                state.status === "won" || state.status === "lost";

            const labelParts = [`Row ${row}, column ${col}`];

            if (cell.revealed) {
                button.classList.add("revealed");

                if (cell.mine) {
                    button.classList.add("mine");
                    button.textContent = "✹";
                    labelParts.push("mine");
                } else if (cell.adjacent > 0) {
                    button.textContent = String(cell.adjacent);
                    button.classList.add(`n${cell.adjacent}`);
                    labelParts.push(`${cell.adjacent} adjacent mines`);
                } else {
                    labelParts.push("empty");
                }
            } else if (cell.flagged) {
                button.classList.add("flagged");
                button.textContent = "🚩";
                labelParts.push("flagged");
            } else {
                labelParts.push("hidden");
            }

            button.setAttribute("aria-label", labelParts.join(", "));
        }
    }
}

// ------------------------------------------------------
// HUD / STATUS
// ------------------------------------------------------

function updateStats() {
    const minutes = Math.floor(state.elapsedSeconds / 60);
    const seconds = state.elapsedSeconds % 60;

    $("timer").textContent =
        `${String(minutes).padStart(2, "0")}:` +
        `${String(seconds).padStart(2, "0")}`;

    $("flags").textContent = state.remainingFlags;
}

function formatGameState(status) {
    const labels = {
        waiting: "Waiting for a game...",
        playing: "Game in progress",
        won: "Victory!",
        lost: "Game over",
        paused: "Paused"
    };

    return labels[status] || status;
}

function setGameState(text) {
    $("gameState").textContent = text;
}

function setMessage(text, type = "") {
    messageEl.textContent = text;
    messageEl.className = "status-message";

    if (type) messageEl.classList.add(type);
}

// ------------------------------------------------------
// UI EVENTS
// ------------------------------------------------------

newGameEl.addEventListener("click", startNewGame);
revealAllEl.addEventListener("click", () => {
    sendAction("reveal_all", 0, 0);
});


minesEl.addEventListener("change", startNewGame);
sizeEl.addEventListener("change", () => {
    const size = Number(sizeEl.value);
    const currentMines = Number(minesEl.value);

    // Keep the mine count valid for the selected board.
    const validOptions = [...minesEl.options].filter(
        option => Number(option.value) < size * size
    );

    for (const option of minesEl.options) {
        option.disabled = Number(option.value) >= size * size;
    }

    if (currentMines >= size * size && validOptions.length) {
        minesEl.value = validOptions[validOptions.length - 1].value;
    }

    startNewGame();
});

// Prevent the browser's context menu on the board.
boardEl.addEventListener("contextmenu", event => {
    event.preventDefault();
});

// Initialize a visual board while waiting for the server.
buildBoard(state.rows, state.cols);
updateStats();