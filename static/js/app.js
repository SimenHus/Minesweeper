import "./websocket.js";
import { gameOverMessage, errorMessage, boardMessage } from "./minesweeper.js";


window.connection.on("board_state", message => {
    boardMessage(message);
});

window.connection.on("game_over", message => {
    gameOverMessage(message);
});

window.connection.on("error", message => {
    errorMessage(message);
});


function requestBoard() {
    window.connection.send("get_state");
}

setInterval(requestBoard, 100);