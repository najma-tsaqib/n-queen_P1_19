
#include "nqueens.h"

#include <cstddef>
#include <string>
#include <vector>

namespace {

// Mencari indeks bit yang aktif.
inline int lowBitIndex(unsigned int bit) {
    int c = 0;
    if ((bit & 0xFFu) == 0u) { c += 8; bit >>= 8; }
    if ((bit & 0xFu) == 0u)  { c += 4; bit >>= 4; }
    if ((bit & 0x3u) == 0u)  { c += 2; bit >>= 2; }
    if ((bit & 0x1u) == 0u)  { c += 1; }
    return c;
}

// Menghitung jumlah bit aktif.
inline std::size_t countBits(unsigned int x) {
    std::size_t c = 0;
    while (x != 0u) { x &= x - 1u; ++c; }
    return c;
}

// Emit false: hanya menghitung jumlah solusi.
// Emit true: menyimpan seluruh solusi.
template <bool Emit>
std::size_t runSearch(int n, const unsigned int* rowMask, unsigned int full,
                      std::vector<std::vector<int>>* out) {
    unsigned int cl[13], d1[13], d2[13], av[13], put[13];
    cl[0] = d1[0] = d2[0] = 0;
    av[0] = rowMask[0];

    const int last = n - 1;
    std::size_t total = 0;
    int row = 0;

    // Pencarian menggunakan bitmask.
    for (;;) {
        unsigned int a = av[row];

        if (a == 0u) {
            if (row == 0) return total;
            --row;
            continue;
        }

        // Mengambil bit paling kanan.
        unsigned int bit = a & (0u - a);
        av[row] = a ^ bit;

        if constexpr (Emit) {
            put[row] = bit;

            // Menyimpan solusi jika semua baris terisi.
            if (row == last) {
                int s[12];
                for (int r = 0; r < n; ++r)
                    s[r] = lowBitIndex(put[r]);

                out->emplace_back(s, s + n);
                continue;
            }
        }

        // Memperbarui kolom dan diagonal.
        unsigned int nc = cl[row] | bit;
        unsigned int n1 = ((d1[row] | bit) << 1) & full;
        unsigned int n2 = (d2[row] | bit) >> 1;

        // Menghitung posisi valid di baris terakhir.
        if constexpr (!Emit) {
            if (row + 1 == last) {
                total += countBits(rowMask[last] & ~(nc | n1 | n2));
                continue;
            }
        }

        ++row;
        cl[row] = nc;
        d1[row] = n1;
        d2[row] = n2;

        // Menentukan posisi yang masih tersedia.
        av[row] = rowMask[row] & ~(nc | n1 | n2);
    }
}

}  // namespace

// Fungsi utama solver Holes.
std::vector<std::vector<int>> solveHoles(
    int n,
    const std::vector<std::string>& grid
) {
    std::vector<std::vector<int>> solutions;

    // Validasi ukuran papan.
    if (n < 4 || n > 12 || static_cast<int>(grid.size()) < n)
        return solutions;

    const unsigned int full = (1u << n) - 1u;
    unsigned int rowMask[13];

    // Membuat mask untuk setiap baris.
    for (int r = 0; r < n; ++r) {
        if (static_cast<int>(grid[r].size()) < n)
            return solutions;

        rowMask[r] = full;

        for (int c = 0; c < n; ++c)
            if (grid[r][c] == 'H')
                rowMask[r] &= ~(1u << c);

        // Berhenti jika satu baris tidak memiliki posisi kosong.
        if (rowMask[r] == 0u) return solutions;
    }

    // Menghitung jumlah seluruh solusi.
    const std::size_t count = runSearch<false>(n, rowMask, full, nullptr);
    if (count == 0) return solutions;

    // Menyiapkan kapasitas penyimpanan solusi.
    solutions.reserve(count);

    // Menjalankan pencarian untuk menyimpan solusi.
    runSearch<true>(n, rowMask, full, &solutions);

    return solutions;
}
