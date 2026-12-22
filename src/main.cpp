
#include "WebServer.hpp"
#include "Board.hpp"


void newGameCallback(Board &board, const crow::json::rvalue &msg) {
    size_t rows = static_cast<size_t>(msg["rows"].u());
    size_t cols = static_cast<size_t>(msg["cols"].u());
    size_t mines = static_cast<size_t>(msg["mines"].u());
    board.requestNewGame(rows, cols, mines);
}

void actionCallback(Board &board, const crow::json::rvalue &msg) {
    size_t row = static_cast<size_t>(msg["row"].u());
    size_t col = static_cast<size_t>(msg["col"].u());
    if (msg["action"].s() == "reveal") {
        board.reveal(row, col);
    }
    else if (msg["action"].s() == "chord") {
        board.chording(row, col);
    }
    else if (msg["action"].s() == "flag") {
        board.flag(row, col);
    }
    else if (msg["action"].s() == "reveal_all") {
        board.revealAll();
    }
}

void getStateCallback(Board &board, WebServer &server) {

    size_t rows = board.getRows();
    size_t cols = board.getCols();
    crow::json::wvalue message;
    message["type"] = "board_state";
    message["rows"] = rows;
    message["cols"] = cols;
    message["mines"] = board.getMines();
    message["remaining_flags"] = board.getMines() - board.getFlagged();
    message["elapsed_seconds"] = board.getElapsedSeconds();
    message["status"] = board.getPlayingStatus() ? "playing" : "paused";

    size_t index = 0;
    for (Cell cell : board.getBoard()) {
        size_t r = index / cols;
        size_t c = index % cols;
        message["cells"][r][c]["revealed"] = cell.is_revealed;
        message["cells"][r][c]["flagged"] = cell.is_flagged;
        message["cells"][r][c]["adjacent"] = cell.adjacent_mines;
        message["cells"][r][c]["mine"] = cell.is_mine;
        index++;
    }

    server.broadcast(message.dump());
}


///////////////////////
// MAIN
///////////////////////

int main() {
    WebServer webInterface;
    Board board;

    webInterface.registerCallback("action", [&board](const crow::json::rvalue &msg) {actionCallback(board, msg);});
    webInterface.registerCallback("new_game", [&board](const crow::json::rvalue &msg) {newGameCallback(board, msg);});
    webInterface.registerCallback("get_state", [&board, &webInterface](const crow::json::rvalue &msg) {getStateCallback(board, webInterface);});

    webInterface.start();

    return 0;
}