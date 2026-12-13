
#include "nqueens.h"

#include <vector>
#include <string>
#include <utility>
#include <cstdlib>
#include <algorithm>

// ============================================================
// NORMAL AND HOLES SOLVER
// ============================================================

namespace {

void searchBasic(
    int n,
    int row,
    const std::vector<std::string>* grid,
    const std::vector<int>& fixedCol,
    std::vector<int>& usedCol,
    std::vector<int>& usedDiag1,
    std::vector<int>& usedDiag2,
    std::vector<int>& current,
    std::vector<std::vector<int>>& solutions
) {
    if (row == n) {
        solutions.push_back(current);
        return;
    }

    int startCol = 0;
    int endCol = n - 1;

    if (fixedCol[row] != -1) {
        startCol = fixedCol[row];
        endCol = fixedCol[row];
    }

    for (int col = startCol; col <= endCol; ++col) {
        if (grid != nullptr && (*grid)[row][col] == 'H') {
            continue;
        }

        int d1 = row - col + n - 1;
        int d2 = row + col;

        if (usedCol[col] || usedDiag1[d1] || usedDiag2[d2]) {
            continue;
        }

        usedCol[col] = 1;
        usedDiag1[d1] = 1;
        usedDiag2[d2] = 1;
        current[row] = col;

        searchBasic(
            n, row + 1, grid, fixedCol,
            usedCol, usedDiag1, usedDiag2,
            current, solutions
        );

        usedCol[col] = 0;
        usedDiag1[d1] = 0;
        usedDiag2[d2] = 0;
    }
}

std::vector<std::vector<int>> solveBasic(
    int n,
    const std::vector<std::string>* grid,
    const std::vector<std::pair<int, int>>* preplaced
) {
    std::vector<std::vector<int>> solutions;

    if (n <= 0) {
        return solutions;
    }

    std::vector<int> fixedCol(n, -1);
    std::vector<int> usedCol(n, 0);
    std::vector<int> usedDiag1(2 * n - 1, 0);
    std::vector<int> usedDiag2(2 * n - 1, 0);
    std::vector<int> current(n, -1);

    // Validate and register preplaced queens.
    if (preplaced != nullptr) {
        for (const auto& queen : *preplaced) {
            int row = queen.first;
            int col = queen.second;

            if (row < 0 || row >= n || col < 0 || col >= n) {
                return solutions;
            }

            if (fixedCol[row] != -1) {
                return solutions;
            }

            int d1 = row - col + n - 1;
            int d2 = row + col;

            if (usedCol[col] || usedDiag1[d1] || usedDiag2[d2]) {
                return solutions;
            }

            fixedCol[row] = col;
            usedCol[col] = 1;
            usedDiag1[d1] = 1;
            usedDiag2[d2] = 1;
        }
    }

    // Reset attack markers. Fixed queens are registered again
    // during the recursive search.
    std::fill(usedCol.begin(), usedCol.end(), 0);
    std::fill(usedDiag1.begin(), usedDiag1.end(), 0);
    std::fill(usedDiag2.begin(), usedDiag2.end(), 0);

    searchBasic(
        n, 0, grid, fixedCol,
        usedCol, usedDiag1, usedDiag2,
        current, solutions
    );

    return solutions;
}

} // namespace

// ============================================================
// NORMAL
// ============================================================

std::vector<std::vector<int>> solveNQueens(int n) {
    return solveBasic(n, nullptr, nullptr);
}

// ============================================================
// PREPLACED
// ============================================================

std::vector<std::vector<int>> solvePreplaced(
    int n,
    const std::vector<std::pair<int, int>>& preplaced
) {
    return solveBasic(n, nullptr, &preplaced);
}

// ============================================================
// HOLES
// ============================================================

std::vector<std::vector<int>> solveHoles(
    int n,
    const std::vector<std::string>& grid
) {
    if (n <= 0 || static_cast<int>(grid.size()) != n) {
        return {};
    }

    for (const auto& row : grid) {
        if (static_cast<int>(row.size()) != n) {
            return {};
        }
    }

    return solveBasic(n, &grid, nullptr);
}

// ============================================================
// WALLED SOLVER
// ============================================================

namespace {

using Board = std::vector<std::pair<int, int>>;

class WalledSearch {
public:
    WalledSearch(
        int n,
        const std::vector<std::string>& grid
    ) : n_(n), grid_(grid) {}

    std::vector<Board> run() {
        search(0, 0);
        return bestBoards_;
    }

private:
    int n_;
    const std::vector<std::string>& grid_;

    Board current_;
    std::vector<Board> bestBoards_;
    int bestSize_ = -1;

    int sign(int value) const {
        if (value > 0) return 1;
        if (value < 0) return -1;
        return 0;
    }

    // Check whether two queens attack each other.
    // A wall between them blocks the attack.
    bool attacks(
        int r1, int c1,
        int r2, int c2
    ) const {
        bool sameLine =
            r1 == r2 ||
            c1 == c2 ||
            std::abs(r1 - r2) == std::abs(c1 - c2);

        if (!sameLine) {
            return false;
        }

        int dr = sign(r2 - r1);
        int dc = sign(c2 - c1);

        int r = r1 + dr;
        int c = c1 + dc;

        while (r != r2 || c != c2) {
            if (grid_[r][c] == 'W') {
                return false;
            }

            r += dr;
            c += dc;
        }

        return true;
    }

    // Check whether a queen can be placed at a position.
    bool canPlace(int row, int col) const {
        for (const auto& queen : current_) {
            if (attacks(
                queen.first, queen.second,
                row, col
            )) {
                return false;
            }
        }

        return true;
    }

    // Count the remaining horizontal free segments.
    // Each segment can contain at most one queen.
    int countRemainingSegments(
        int row,
        int startCol
    ) const {
        int count = 0;

        for (int r = row; r < n_; ++r) {
            int c = (r == row) ? startCol : 0;

            while (c < n_) {
                if (grid_[r][c] == 'W') {
                    ++c;
                    continue;
                }

                ++count;

                while (c < n_ && grid_[r][c] != 'W') {
                    ++c;
                }
            }
        }

        return count;
    }

    // Save every board with the maximum number of queens.
    void finish() {
        int size = static_cast<int>(current_.size());

        if (size > bestSize_) {
            bestSize_ = size;
            bestBoards_.clear();
            bestBoards_.push_back(current_);
        } else if (size == bestSize_) {
            bestBoards_.push_back(current_);
        }
    }

    // Process the next horizontal segment.
    void search(int row, int startCol) {
        int upperBound =
            static_cast<int>(current_.size()) +
            countRemainingSegments(row, startCol);

        if (upperBound < bestSize_) {
            return;
        }

        if (row >= n_) {
            finish();
            return;
        }

        // Find the next free segment in this row.
        int col = startCol;

        while (col < n_ && grid_[row][col] == 'W') {
            ++col;
        }

        // No more free segments in this row.
        if (col >= n_) {
            search(row + 1, 0);
            return;
        }

        int segmentStart = col;

        while (col < n_ && grid_[row][col] != 'W') {
            ++col;
        }

        int segmentEnd = col;

        // Option 1: leave this segment empty.
        search(row, segmentEnd);

        // Option 2: place one queen in this segment.
        for (int c = segmentStart; c < segmentEnd; ++c) {
            if (!canPlace(row, c)) {
                continue;
            }

            current_.emplace_back(row, c);

            search(row, segmentEnd);

            current_.pop_back();
        }
    }
};

} // namespace

// ============================================================
// WALLED
// ============================================================

std::vector<std::vector<std::pair<int, int>>> solveWalled(
    int n,
    const std::vector<std::string>& grid
) {
    if (n <= 0 || static_cast<int>(grid.size()) != n) {
        return {};
    }

    for (const auto& row : grid) {
        if (static_cast<int>(row.size()) != n) {
            return {};
        }
    }

    WalledSearch solver(n, grid);
    return solver.run();
}
