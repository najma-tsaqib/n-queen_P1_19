
#include "nqueens.h"

#include <vector>
#include <utility>

namespace {

// Mencari indeks bit paling rendah yang bernilai 1.
inline int lowestBitIndex(unsigned int bit) {
    int i = 0;

    while ((bit & 1u) == 0u) {
        bit >>= 1;
        ++i;
    }

    return i;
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

    // Menyimpan kolom queen tetap pada setiap baris.
    int fixedCol[12];

    for (int i = 0; i < n; ++i) {
        fixedCol[i] = -1;
    }

    // Mask untuk memeriksa konflik queen tetap.
    unsigned int fixedCols = 0;
    unsigned int fixedDiag1 = 0;
    unsigned int fixedDiag2 = 0;

    // Validasi posisi queen yang sudah ditentukan.
    for (const auto& queen : preplaced) {
        int row = queen.first;
        int col = queen.second;

        if (row < 0 || row >= n || col < 0 || col >= n) {
            return solutions;
        }

        if (fixedCol[row] != -1 && fixedCol[row] != col) {
            return solutions;
        }

        if (fixedCol[row] == col) {
            continue;
        }

        unsigned int colBit = 1u << col;
        unsigned int diag1Bit = 1u << (row - col + n - 1);
        unsigned int diag2Bit = 1u << (row + col);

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

    // Mask seluruh kolom pada papan.
    const unsigned int full = (1u << n) - 1u;

    // Menyimpan posisi queen pada papan saat ini.
    std::vector<int> current(n, -1);

    for (int r = 0; r < n; ++r) {
        current[r] = fixedCol[r];
    }

    // Menyimpan baris yang belum memiliki queen tetap.
    int freeRows[12];

    // Menyimpan jarak antarbaris bebas.
    int gapAfter[12];

    // Menyimpan posisi yang diserang queen tetap.
    unsigned int blocked[12];

    int m = 0;

    // Menghitung posisi terlarang pada setiap baris bebas.
    for (int r = 0; r < n; ++r) {
        if (fixedCol[r] != -1) {
            continue;
        }

        unsigned int mask = fixedCols;

        for (int fr = 0; fr < n; ++fr) {
            int fc = fixedCol[fr];

            if (fc == -1) {
                continue;
            }

            int dist = r > fr ? r - fr : fr - r;

            if (fc + dist < n) {
                mask |= 1u << (fc + dist);
            }

            if (fc - dist >= 0) {
                mask |= 1u << (fc - dist);
            }
        }

        freeRows[m] = r;
        blocked[m] = mask & full;
        ++m;
    }

    // Menghitung jarak antarbaris bebas.
    for (int i = 0; i + 1 < m; ++i) {
        gapAfter[i] = freeRows[i + 1] - freeRows[i];
    }

    // Jika semua posisi sudah ditentukan dan valid.
    if (m == 0) {
        solutions.push_back(current);
        return solutions;
    }

    // State pencarian untuk setiap tingkat DFS.
    unsigned int colsAt[12];
    unsigned int dlAt[12];
    unsigned int drAt[12];
    unsigned int availAt[12];

    colsAt[0] = 0;
    dlAt[0] = 0;
    drAt[0] = 0;

    // Kandidat kolom valid pada baris bebas pertama.
    availAt[0] = full & ~blocked[0];

    int d = 0;
    const int last = m - 1;

    // Iterative Depth-First Search.
    for (;;) {
        unsigned int a = availAt[d];

        // Tidak ada kandidat: kembali ke tingkat sebelumnya.
        if (a == 0) {
            if (d == 0) {
                break;
            }

            --d;
            continue;
        }

        // Mengambil bit valid paling rendah.
        unsigned int bit = a & (~a + 1u);

        // Menghapus kandidat yang sudah dipilih.
        availAt[d] = a ^ bit;

        // Menentukan kolom queen saat ini.
        current[freeRows[d]] = lowestBitIndex(bit);

        // Jika seluruh baris bebas sudah terisi.
        if (d == last) {
            solutions.push_back(current);
            continue;
        }

        // Memperbarui status kolom dan diagonal.
        unsigned int nc = colsAt[d] | bit;

        const int gap = gapAfter[d];

        unsigned int nl = ((dlAt[d] | bit) << gap) & full;
        unsigned int nr = (drAt[d] | bit) >> gap;

        // Melanjutkan pencarian ke baris bebas berikutnya.
        ++d;

        colsAt[d] = nc;
        dlAt[d] = nl;
        drAt[d] = nr;

        // Menghitung kandidat kolom valid berikutnya.
        availAt[d] = full & ~(nc | nl | nr | blocked[d]);
    }

    return solutions;
}
