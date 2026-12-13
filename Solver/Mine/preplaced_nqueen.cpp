
#include "nqueens.h"

#include <vector>
#include <utility>

namespace {

void searchPreplaced(
    int n,
    int row,
    unsigned int cols,
    unsigned int diagLeft,
    unsigned int diagRight,
    unsigned int fullMask,
    const std::vector<int>& fixedCol,
    std::vector<int>& current,
    std::vector<std::vector<int>>& solutions
) {
    // All rows have been filled.
    if (row == n) {
        solutions.push_back(current);
        return;
    }

    // Find columns that are not under attack.
    unsigned int available =
        fullMask & ~(cols | diagLeft | diagRight);

    // A preplaced queen must stay in its original position.
    if (fixedCol[row] != -1) {
        unsigned int bit = 1u << fixedCol[row];

        // The fixed position is under attack.
        if ((available & bit) == 0) {
            return;
        }

        current[row] = fixedCol[row];

        searchPreplaced(
            n,
            row + 1,
            cols | bit,
            ((diagLeft | bit) << 1) & fullMask,
            (diagRight | bit) >> 1,
            fullMask,
            fixedCol,
            current,
            solutions
        );

        return;
    }

    // Try every available column.
    for (int col = 0; col < n; ++col) {
        unsigned int bit = 1u << col;

        if ((available & bit) == 0) {
            continue;
        }

        current[row] = col;

        searchPreplaced(
            n,
            row + 1,
            cols | bit,
            ((diagLeft | bit) << 1) & fullMask,
            (diagRight | bit) >> 1,
            fullMask,
            fixedCol,
            current,
            solutions
        );
    }
}

} // namespace

std::vector<std::vector<int>> solvePreplaced(
    int n,
    const std::vector<std::pair<int, int>>& preplaced
) {
    std::vector<std::vector<int>> solutions;

    if (n < 4 || n > 12) {
        return solutions;
    }

    // Store the fixed column of each row.
    std::vector<int> fixedCol(n, -1);

    // Validate preplaced positions.
    unsigned int fixedCols = 0;
    unsigned int fixedDiag1 = 0;
    unsigned int fixedDiag2 = 0;

    for (const auto& queen : preplaced) {
        int row = queen.first;
        int col = queen.second;

        // Check board boundaries.
        if (row < 0 || row >= n || col < 0 || col >= n) {
            return solutions;
        }

        // Two different fixed columns in the same row.
        if (fixedCol[row] != -1 && fixedCol[row] != col) {
            return solutions;
        }

        // Ignore an identical repeated position.
        if (fixedCol[row] == col) {
            continue;
        }

        unsigned int colBit = 1u << col;
        unsigned int diag1Bit = 1u << (row - col + n - 1);
        unsigned int diag2Bit = 1u << (row + col);

        // Check conflicts between fixed queens.
        if ((fixedCols & colBit) ||
            (fixedDiag1 & diag1Bit) ||
            (fixedDiag2 & diag2Bit)) {
            return solutions;
        }

        fixedCol[row] = col;

        fixedCols |= colBit;
        fixedDiag1 |= diag1Bit;
        fixedDiag2 |= diag2Bit;
    }

    std::vector<int> current(n, -1);

    unsigned int fullMask = (1u << n) - 1u;

    searchPreplaced(
        n,
        0,
        0,
        0,
        0,
        fullMask,
        fixedCol,
        current,
        solutions
    );

    return solutions;
}
