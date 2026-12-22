#include "Board.hpp"


Cell &Board::getCell_(size_t row, size_t col) {return board_[getCoordIndex_(row, col)];}
Cell &Board::getCell_(size_t index) {return board_[index];}

size_t Board::getCoordIndex_(size_t row, size_t col) {return (row * cols_ + col);}
std::pair<size_t, size_t> Board::getCoords_(size_t index) {
    size_t row = index / cols_;
    size_t col = index % cols_;
    return {row, col};
}

bool Board::isInbound_(size_t index) {
    auto [row, col] = getCoords_(index);
    return isInbound_(row, col);
}

bool Board::isInbound_(size_t row, size_t col) {
    if (row < 0 || row >= rows_) {
        return false;
    }
    if (col < 0 || col >= cols_) {
        return false;
    }

    return true;
}

void Board::reveal(size_t index) {
    size_t row;
    size_t col;
    {
        std::lock_guard<std::mutex> lock(mtx);
        auto [r, c] = getCoords_(index);
        row = r;
        col = c;
    }
    return reveal(row, col);
}

void Board::reveal(size_t row, size_t col) {
    if (firstClick_) {
        generateBoard(row, col);
        firstClick_ = false;
    }

    bool autoChord = false; // Check if auto-chording and handle possible deadlock
    { // Encapsulate lock
        std::lock_guard<std::mutex> lock(mtx);
        Cell &cell = getCell_(row, col);
        if (cell.is_flagged) {
            return;
        }
        cell.is_revealed = true;
    
        // Check if mine and handle
        if (cell.adjacent_mines == 0) {
            autoChord = true;
        }
    }

    // Detected no adjacent mines, perform auto-chording
    if (autoChord) {
        chording(row, col); // No deadlock since lock is released
    }
}

void Board::revealAll() {
    if (firstClick_) {
        generateBoard(0, 0);
        firstClick_ = false;
    }
    std::lock_guard<std::mutex> lock(mtx);
    for (auto &cell : board_) {
        cell.is_revealed = true;
    }
}

void Board::flag(size_t row, size_t col) {
    std::lock_guard<std::mutex> lock(mtx);
    Cell &cell = getCell_(row, col);
    if (cell.is_flagged) {
        cell.is_flagged = false;
        flagged_--;
    }
    else {
        cell.is_flagged = true;
        flagged_++;
    }
}

void Board::chording(size_t row, size_t col) {
    std::unordered_set<size_t> region;
    size_t flagCounter = 0;
    bool chord;
    {
        std::lock_guard<std::mutex> lock(mtx);
        std::unordered_set<size_t> idx = getSurroundingRegionIndeces_(getCoordIndex_(row, col));
        for (auto index : idx) { // Add to neighbouring region only cells that have not already been revealed
            if (!board_[index].is_revealed) {
                region.insert(index);
            }
            if (board_[index].is_flagged) {
                flagCounter++;
            }
        }

        chord = flagCounter == board_[getCoordIndex_(row, col)].adjacent_mines ? true : false; 
    }
    // Not enough mines flagged to chord
    if (!chord) {
        return;
    }
    for (auto index : region) {
        reveal(index);
    }
}

void Board::resetBoard_() {
    board_.clear();
    board_.resize(rows_*cols_);
}

void Board::requestNewGame(size_t rows, size_t cols, size_t mines, std::optional<size_t> seed) {
    std::lock_guard<std::mutex> lock(mtx);
    if (seed.has_value()) {
        seed_ = seed.value();
    }
    else {
        seed_ = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    }

    rows_ = rows;
    cols_ = cols;
    mines_ = mines;
    flagged_ = 0;
    is_playing_ = true;
    firstClick_ = true;
    resetBoard_();
}

void Board::generateBoard(size_t firstClickRow, size_t firstClickCol) {
    std::lock_guard<std::mutex> lock(mtx);
    // Locate starting region
    std::unordered_set<size_t> startRegionIndeces = getSurroundingRegionIndeces_(firstClickRow, firstClickCol);
    startRegionIndeces.insert(getCoordIndex_(firstClickRow, firstClickCol));
    
    std::mt19937 gen(seed_);
    size_t n = board_.size();

    std::unordered_set<size_t> mineLocationIndeces;
    std::vector<size_t> eligibleCells;

    // Store eligible cells to place mines
    for (size_t i = 0; i < n; i++) {
        if (startRegionIndeces.find(i) != startRegionIndeces.end()) {
            continue; // Skip starting region
        }
        eligibleCells.push_back(i);
    }

    // Randomize mine placement. Include logic to skip mine placement if needed
    // Use forward Fisher-Yates shuffle for randomization https://en.wikipedia.org/wiki/Fisher%E2%80%93Yates_shuffle
    for (size_t i = 1; i < eligibleCells.size(); i++) {
        std::uniform_int_distribution<size_t> dist(0, i - 1);
        size_t j = dist(gen);

        std::swap(eligibleCells[i], eligibleCells[j]);
    }

    for (size_t i = 0; i < mines_; i++) {
        size_t mineIndex = eligibleCells[i]; // Choose first n mines from random index list
        board_[mineIndex].is_mine = true;
        // Inform surrounding cells that a mine is nearby
        for (size_t index : getSurroundingRegionIndeces_(mineIndex)) {
            board_[index].adjacent_mines++;
        }
    }
}

std::unordered_set<size_t> Board::getSurroundingRegionIndeces_(size_t row, size_t col) {
    std::unordered_set<size_t> region;

    std::vector<std::pair<size_t, size_t>> cells = {
        {row - 1, col - 1}, {row - 1, col}, {row - 1, col + 1},
        {row, col - 1}, {row, col + 1},
        {row + 1, col - 1}, {row + 1, col}, {row + 1, col + 1}
    };

    // Loop through possible pairs and check if they are inbounds. If so, add to result
    for (auto [r, c] : cells) {
        if (isInbound_(r, c)) {
            region.insert(getCoordIndex_(r, c));
        }
    }

    return region;
}


std::unordered_set<size_t> Board::getSurroundingRegionIndeces_(size_t index) {
    auto [row, col] = getCoords_(index);
    return getSurroundingRegionIndeces_(row, col);
}