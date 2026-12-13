
#include "nqueens.h"

#include <vector>

namespace {

// Menghitung indeks bit.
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

// Proses pencarian posisi ratu.
void runSearch(
    int n,
    const unsigned int* lim,
    unsigned int full,
    std::vector<std::vector<int>>& out
) {
    // Array untuk menyimpan status pencarian.
    unsigned int cl[13];
    unsigned int d1[13];
    unsigned int d2[13];
    unsigned int av[13];
    unsigned int put[13];

    cl[0] = d1[0] = d2[0] = 0;
    av[0] = lim[0];

    const int last = n - 1;
    int row = 0;

    // Backtracking menggunakan bitmask.
    for (;;) {
        unsigned int a = av[row];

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

        // Menyimpan solusi.
        if (row == last) {
            int c[12];

            for (int r = 0; r < n; ++r) {
                c[r] = lowBitIndex(put[r]);
            }

            out.emplace_back(c, c + n);

            // Solusi pencerminan.
            for (int r = 0; r < n; ++r) {
                c[r] = last - c[r];
            }

            out.emplace_back(c, c + n);

            continue;
        }

        // Update mask.
        unsigned int nc = cl[row] | bit;
        unsigned int n1 = ((d1[row] | bit) << 1) & full;
        unsigned int n2 = (d2[row] | bit) >> 1;

        ++row;

        cl[row] = nc;
        d1[row] = n1;
        d2[row] = n2;

        av[row] = full & ~(nc | n1 | n2) & lim[row];
    }
}

}

std::vector<std::vector<int>> solveNQueens(int n) {

    std::vector<std::vector<int>> solutions;

    // Validasi ukuran papan.
    if (n < 4 || n > 12) {
        return solutions;
    }

    const unsigned int full = (1u << n) - 1u;
    const int half = n / 2;

    unsigned int lim[13];

    // Inisialisasi batas kolom.
    for (int r = 0; r < n; ++r) {
        lim[r] = full;
    }

    // Pencarian setengah bagian kiri.
    lim[0] = (1u << half) - 1u;

    runSearch(n, lim, full, solutions);

    // Penanganan kolom tengah untuk N ganjil.
    if (n & 1) {

        lim[0] = 1u << half;
        lim[1] = (1u << half) - 1u;

        runSearch(n, lim, full, solutions);
    }

    return solutions;
}
