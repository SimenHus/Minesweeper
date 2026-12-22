#pragma once
#include <cstdint>
#include <vector>
#include <random>
#include <optional>
#include <algorithm>
#include <utility>
#include <mutex>
#include <unordered_set>
#include <chrono>

#include <iostream>

struct Cell {
    bool is_mine = false;
    bool is_revealed = false;
    bool is_flagged = false;
    size_t adjacent_mines = 0;
};

class Board {

    size_t rows_;
    size_t cols_;
    size_t mines_;
    size_t flagged_;
    std::vector<Cell> board_;
    size_t seed_;

    std::mutex mtx;

    bool is_playing_;
    bool firstClick_;
    
    void resetBoard_();
    size_t getCoordIndex_(size_t row, size_t col);
    std::pair<size_t, size_t> getCoords_(size_t index);
    std::unordered_set<size_t> getSurroundingRegionIndeces_(size_t row, size_t col);
    std::unordered_set<size_t> getSurroundingRegionIndeces_(size_t index);
    Cell &getCell_(size_t row, size_t col);
    Cell &getCell_(size_t index);
    bool isInbound_(size_t row, size_t col);
    bool isInbound_(size_t index);
    
public:
    Board() {requestNewGame(16, 16, 40);}
    
    void generateBoard(size_t firstClickRow, size_t firstClickCol);
    void reveal(size_t row, size_t col);
    void reveal(size_t index);
    void revealAll();
    void flag(size_t row, size_t col);
    void chording(size_t row, size_t col);

    void requestNewGame(size_t rows, size_t cols, size_t mines, std::optional<size_t> seed = std::nullopt);

    size_t getRows() {std::lock_guard<std::mutex> lock(mtx); return rows_;}
    size_t getCols() {std::lock_guard<std::mutex> lock(mtx); return cols_;}
    bool getPlayingStatus() {std::lock_guard<std::mutex> lock(mtx); return is_playing_;}
    size_t getMines() {std::lock_guard<std::mutex> lock(mtx); return mines_;}
    size_t getFlagged() {std::lock_guard<std::mutex> lock(mtx); return flagged_;}
    size_t getElapsedSeconds() {return 0;}
    std::vector<Cell> getBoard() {std::lock_guard<std::mutex> lock(mtx); return board_;}
};