
#include "nqueens.h"

#include <vector>

namespace {

void searchBitmask(
    int n,
    int row,
    unsigned int cols,
    unsigned int diag1,
    unsigned int diag2,
    unsigned int fullMask,
    std::vector<int>& current,
    std::vector<std::vector<int>>& solutions
) {
    // If all rows have queens, save the solution.
    if (row == n) {
        solutions.push_back(current);
        return;
    }

    // Find available columns.
    unsigned int available =
        fullMask & ~(cols | diag1 | diag2);

    // Try every available column.
    while (available != 0) {

        // Get the rightmost available bit.
        unsigned int bit = available & (~available + 1u);

        // Remove the selected bit.
        available ^= bit;

        // Convert the bit position into a column index.
        int col = 0;
        unsigned int temp = bit;

        while (temp > 1) {
            temp >>= 1;
            col++;
        }

        // Place queen in the current row.
        current[row] = col;

        // Continue searching in the next row.
        searchBitmask(
            n,
            row + 1,
            cols | bit,
            (diag1 | bit) << 1,
            (diag2 | bit) >> 1,
            fullMask,
            current,
            solutions
        );
    }
}

} // namespace

std::vector<std::vector<int>> solveNQueens(int n) {

    std::vector<std::vector<int>> solutions;

    if (n < 4 || n > 12) {
        return solutions;
    }

    // Create a mask containing all board columns.
    unsigned int fullMask = (1u << n) - 1;

    // Store the column position of each queen.
    std::vector<int> current(n, -1);

    // Start backtracking from the first row.
    searchBitmask(
        n,
        0,
        0,
        0,
        0,
        fullMask,
        current,
        solutions
    );

    return solutions;
}
