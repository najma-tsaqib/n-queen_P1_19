
#include "nqueens.h"

#include <vector>
#include <string>

namespace {

// Mencari indeks bit.
inline int lowBitIndex(unsigned int bit) {
    int c = 0;

    if ((bit & 0xFFu) == 0u) {
        c += 8;
        bit >>= 8;
    }

    if ((bit & 0xFu) == 0u) {
        c += 4;
        bit >>= 4;
    }

    if ((bit & 0x3u) == 0u) {
        c += 2;
        bit >>= 2;
    }

    if ((bit & 0x1u) == 0u) {
        c += 1;
    }

    return c;
}

// Proses pencarian solusi.
void runSearch(
    int n,
    const unsigned int* rowMask,
    unsigned int full,
    std::vector<std::vector<int>>& out
) {
    unsigned int cl[13];
    unsigned int d1[13];
    unsigned int d2[13];
    unsigned int av[13];
    unsigned int put[13];

    cl[0] = d1[0] = d2[0] = 0;

    // Kandidat awal pada baris pertama.
    av[0] = rowMask[0];

    const int last = n - 1;
    int row = 0;

    // Pencarian menggunakan bitmask.
    for (;;) {
        unsigned int a = av[row];

        // Kembali ke baris sebelumnya jika tidak ada kandidat.
        if (a == 0u) {
            if (row == 0) {
                return;
            }

            --row;
            continue;
        }

        // Mengambil bit paling kanan.
        unsigned int bit = a & (0u - a);

        av[row] = a ^ bit;
        put[row] = bit;

        // Menyimpan solusi jika semua baris sudah terisi.
        if (row == last) {
            int solution[12];

            for (int r = 0; r < n; ++r) {
                solution[r] = lowBitIndex(put[r]);
            }

            out.emplace_back(solution, solution + n);
            continue;
        }

        // Update kolom dan diagonal.
        unsigned int nc = cl[row] | bit;
        unsigned int n1 = ((d1[row] | bit) << 1) & full;
        unsigned int n2 = (d2[row] | bit) >> 1;

        ++row;

        cl[row] = nc;
        d1[row] = n1;
        d2[row] = n2;

        // Menghitung posisi yang masih tersedia.
        av[row] = rowMask[row] & ~(nc | n1 | n2);
    }
}

}

// Fungsi utama Holes.
std::vector<std::vector<int>> solveHoles(
    int n,
    const std::vector<std::string>& grid
) {
    std::vector<std::vector<int>> solutions;

    // Validasi ukuran papan.
    if (n < 4 || n > 12 || (int)grid.size() < n) {
        return solutions;
    }

    const unsigned int full = (1u << n) - 1u;

    unsigned int rowMask[13];

    // Membuat mask untuk setiap baris.
    for (int r = 0; r < n; ++r) {

        if ((int)grid[r].size() < n) {
            return solutions;
        }

        rowMask[r] = full;

        for (int c = 0; c < n; ++c) {
            if (grid[r][c] == 'H') {
                rowMask[r] &= ~(1u << c);
            }
        }
    }

    // Menjalankan pencarian.
    runSearch(n, rowMask, full, solutions);

    return solutions;
}
