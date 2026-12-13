
#include "nqueens.h"
#include <vector>
#include <string>
#include <utility>
#include <algorithm>
#include <cstdlib>

using namespace std;

// =====================================================
// HELPER: NORMAL, PRE-PLACED, DAN HOLES
// =====================================================

namespace {

// Recursive Backtracking untuk satu queen setiap baris
void backtrack(
    int n,
    int row,
    vector<int>& board,
    vector<vector<int>>& solutions,
    vector<bool>& usedCol,
    vector<bool>& usedDiag1,
    vector<bool>& usedDiag2,
    const vector<string>* grid,
    const vector<int>& fixed
) {
    // Semua baris sudah terisi
    if (row == n) {
        solutions.push_back(board);
        return;
    }

    // Jika baris ini memiliki queen yang dikunci
    int start = 0;
    int end = n - 1;

    if (fixed[row] != -1) {
        start = fixed[row];
        end = fixed[row];
    }

    for (int col = start; col <= end; col++) {

        // Tidak boleh menempati lubang
        if (grid != nullptr && (*grid)[row][col] == 'H')
            continue;

        int d1 = row - col + n - 1;
        int d2 = row + col;

        // Cek kolom dan kedua diagonal
        if (usedCol[col] ||
            usedDiag1[d1] ||
            usedDiag2[d2]) {
            continue;
        }

        // Pilih posisi queen
        board[row] = col;
        usedCol[col] = true;
        usedDiag1[d1] = true;
        usedDiag2[d2] = true;

        // Lanjut ke baris berikutnya
        backtrack(
            n, row + 1, board, solutions,
            usedCol, usedDiag1, usedDiag2,
            grid, fixed
        );

        // BACKTRACK: batalkan pilihan
        board[row] = -1;
        usedCol[col] = false;
        usedDiag1[d1] = false;
        usedDiag2[d2] = false;
    }
}

// Fungsi umum untuk tiga kasus
vector<vector<int>> solveBasic(
    int n,
    const vector<string>* grid,
    const vector<int>& fixed
) {
    vector<vector<int>> solutions;

    if (n < 1)
        return solutions;

    vector<int> board(n, -1);

    vector<bool> usedCol(n, false);
    vector<bool> usedDiag1(2 * n - 1, false);
    vector<bool> usedDiag2(2 * n - 1, false);

    // Validasi posisi queen yang dikunci
    for (int row = 0; row < n; row++) {
        if (fixed[row] == -1)
            continue;

        int col = fixed[row];

        if (col < 0 || col >= n)
            return {};

        if (grid != nullptr && (*grid)[row][col] == 'H')
            return {};

        int d1 = row - col + n - 1;
        int d2 = row + col;

        if (usedCol[col] || usedDiag1[d1] || usedDiag2[d2])
            return {};

        usedCol[col] = true;
        usedDiag1[d1] = true;
        usedDiag2[d2] = true;
    }

    // Reset karena validasi hanya memastikan fixed valid.
    fill(usedCol.begin(), usedCol.end(), false);
    fill(usedDiag1.begin(), usedDiag1.end(), false);
    fill(usedDiag2.begin(), usedDiag2.end(), false);

    backtrack(
        n, 0, board, solutions,
        usedCol, usedDiag1, usedDiag2,
        grid, fixed
    );

    return solutions;
}

} // namespace

// =====================================================
// 1. NORMAL N-QUEENS
// =====================================================

vector<vector<int>> solveNQueens(int n) {

    vector<int> fixed(n, -1);

    return solveBasic(n, nullptr, fixed);
}

// =====================================================
// 2. PRE-PLACED N-QUEENS
// =====================================================

vector<vector<int>> solvePreplaced(
    int n,
    const vector<pair<int, int>>& preplaced
) {

    if (n < 1)
        return {};

    vector<int> fixed(n, -1);

    for (auto [row, col] : preplaced) {

        if (row < 0 || row >= n ||
            col < 0 || col >= n) {
            return {};
        }

        // Dua queen tidak boleh dikunci pada baris sama
        if (fixed[row] != -1 && fixed[row] != col)
            return {};

        fixed[row] = col;
    }

    return solveBasic(n, nullptr, fixed);
}

// =====================================================
// 3. HOLES N-QUEENS
// =====================================================

vector<vector<int>> solveHoles(
    int n,
    const vector<string>& grid
) {

    if (n < 1 || (int)grid.size() != n)
        return {};

    for (const string& row : grid) {
        if ((int)row.size() != n)
            return {};

        for (char cell : row) {
            if (cell != '.' && cell != 'H')
                return {};
        }
    }

    vector<int> fixed(n, -1);

    return solveBasic(n, &grid, fixed);
}

// =====================================================
// 4. WALLED N-QUEENS
// =====================================================

namespace {

// Mengecek apakah dua queen saling menyerang.
// Wall yang berada di antara keduanya menghentikan serangan.
bool attacks(
    int r1, int c1,
    int r2, int c2,
    const vector<string>& grid
) {
    int dr = r2 - r1;
    int dc = c2 - c1;

    if (!(dc == 0 || abs(dc) == abs(dr)))
        return false;

    int stepR = (dr > 0) ? 1 : -1;
    int stepC = (dc > 0) ? 1 : (dc < 0 ? -1 : 0);

    int r = r1 + stepR;
    int c = c1 + stepC;

    // Periksa semua sel di antara dua queen
    while (r != r2 || c != c2) {

        if (grid[r][c] == 'W')
            return false;

        r += stepR;
        c += stepC;
    }

    return true;
}

// Membuat semua pilihan queen dalam satu baris.
// Setiap segmen bebas yang dipisahkan wall
// boleh berisi maksimal satu queen.
void generateRowOptions(
    int n,
    int row,
    const vector<string>& grid,
    int col,
    vector<int>& current,
    vector<vector<int>>& options
) {
    if (col >= n) {
        options.push_back(current);
        return;
    }

    if (grid[row][col] == 'W') {
        generateRowOptions(
            n, row, grid, col + 1,
            current, options
        );
        return;
    }

    // Pilihan 1: tidak menaruh queen di segmen ini.
    int next = col;

    while (next < n && grid[row][next] != 'W')
        next++;

    generateRowOptions(
        n, row, grid, next,
        current, options
    );

    // Pilihan 2: menaruh satu queen pada segmen.
    for (int c = col; c < next; c++) {

        current.push_back(c);

        generateRowOptions(
            n, row, grid, next,
            current, options
        );

        current.pop_back();
    }
}

// Backtracking untuk mencari semua papan optimal
void searchWalled(
    int n,
    int row,
    const vector<string>& grid,
    const vector<vector<vector<int>>>& rowOptions,
    vector<pair<int, int>>& board,
    int count,
    int upperBound,
    int& best,
    vector<vector<pair<int, int>>>& solutions
) {

    // Pruning: cabang tidak mungkin mengalahkan best
    if (count + upperBound < best)
        return;

    // Semua baris sudah diperiksa
    if (row == n) {

        if (count > best) {
            best = count;
            solutions.clear();
        }

        if (count == best)
            solutions.push_back(board);

        return;
    }

    for (const vector<int>& option : rowOptions[row]) {

        bool valid = true;

        // Cek serangan dengan semua queen sebelumnya
        for (int col : option) {

            for (auto [r, c] : board) {

                if (attacks(r, c, row, col, grid)) {
                    valid = false;
                    break;
                }
            }

            if (!valid)
                break;
        }

        if (!valid)
            continue;

        // Tambahkan queen pada baris sekarang
        for (int col : option)
            board.push_back({row, col});

        int added = (int)option.size();

        searchWalled(
            n,
            row + 1,
            grid,
            rowOptions,
            board,
            count + added,
            upperBound - (int)rowOptions[row][0].size(),
            best,
            solutions
        );

        // Backtrack
        for (int i = 0; i < added; i++)
            board.pop_back();
    }
}

} // namespace

vector<vector<pair<int, int>>> solveWalled(
    int n,
    const vector<string>& grid
) {

    if (n < 1 || (int)grid.size() != n)
        return {};

    for (const string& row : grid) {
        if ((int)row.size() != n)
            return {};

        for (char cell : row) {
            if (cell != '.' && cell != 'W')
                return {};
        }
    }

    // Buat seluruh kemungkinan pilihan setiap baris
    vector<vector<vector<int>>> rowOptions(n);

    vector<int> empty;

    int totalUpperBound = 0;

    for (int r = 0; r < n; r++) {

        generateRowOptions(
            n, r, grid, 0, empty, rowOptions[r]
        );

        // Urutkan dari jumlah queen terbanyak
        sort(
            rowOptions[r].begin(),
            rowOptions[r].end(),
            [](const vector<int>& a, const vector<int>& b) {
                return a.size() > b.size();
            }
        );

        totalUpperBound +=
            (int)rowOptions[r][0].size();
    }

    vector<pair<int, int>> board;

    vector<vector<pair<int, int>>> solutions;

    int best = -1;

    searchWalled(
        n, 0, grid, rowOptions,
        board, 0, totalUpperBound,
        best, solutions
    );

    return solutions;
}
