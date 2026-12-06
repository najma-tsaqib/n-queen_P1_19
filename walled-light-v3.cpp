// Walled N-Queens — Kelompok 19 — memory-lean solver (light v3).
//
// Exact: every board with the most queens is returned once, and nothing is written to memory besides the answer.
//  * Memory: the search keeps all of its state in scalar parameters and locals (in WebAssembly those are engine
//    registers, not linear memory): no arrays, no structs, no tables, no memo. A first pass only counts the boards with
//    the target number of queens; the answer is then reserved to exactly that many boards and filled by a second pass,
//    each board allocated once at its exact size.
//  * Search (bit board): the free cells of the board are one 192-bit mask, row r in the 16-bit lane (r & 3) of word
//    r >> 2, plus the same board transposed (columns as lanes). A queen removes the cells she attacks, worked out on the
//    spot along her row, column and diagonals up to the walls. Every row segment and every column segment holds one
//    queen at most; with open = cells that are not walls, low = the lowest cell of each segment and top = the bit just
//    above each segment, ((open ^ free) + low) & top has the top bit of every segment with no free cell left, four rows
//    at once. The search branches on the segment with the fewest free cells, from the family (rows or columns) that
//    sets the bound: a queen on one of its cells, or none.
//  * Targets go from the upper bound down; the first target with boards is the optimum.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using Board = std::vector<std::pair<int, int>>;
using Boards = std::vector<Board>;
using u64 = uint64_t;

inline u64 lowOf(u64 o) { return o & ~(o << 1); }        // lowest cell of each segment (lanes never carry: bits 12..15 are 0)
inline u64 topOf(u64 o) { return (o + lowOf(o)) & ~o; }  // the bit just above each segment
inline u64 deadOf(u64 o, u64 f) { return ((o ^ f) + lowOf(o)) & topOf(o); }
inline u64 pick(int w, u64 a, u64 b, u64 c) { return w == 0 ? a : w == 1 ? b : c; }
inline uint32_t laneOf(int i, u64 a, u64 b, u64 c) { return static_cast<uint32_t>(pick(i >> 2, a, b, c) >> ((i & 3) << 4)) & 0xFFFu; }
inline u64 bitAt(int i, int j) { return 1ull << (((i & 3) << 4) + j); }

// The run of set bits of `x` that holds bit j.
inline uint32_t runAt(uint32_t x, int j) {
  uint32_t b = 1u << j;
  uint32_t up = x & ~(x + b);  // bits j.. up to the top of the run
  uint32_t zeros = ~x & (b - 1);
  uint32_t down = zeros ? (b - 1) & ~((2u << (31 - __builtin_clz(zeros))) - 1) : b - 1;
  return up | down;
}

// Boards with exactly `target` queens below this point: counted, or (out != nullptr) also written.
// f*: free cells (rows as lanes), t*: the same transposed, q*: queens so far (rows as lanes), o*/p*: cells that are
// not walls in both layouts.
u64 go(u64 f0, u64 f1, u64 f2, u64 t0, u64 t1, u64 t2, u64 q0, u64 q1, u64 q2, int placed, int target, u64 o0, u64 o1,
       u64 o2, u64 p0, u64 p1, u64 p2, int n, Boards* out) {
  if (!(f0 | f1 | f2)) {
    if (placed != target) return 0;
    if (out) {
      out->emplace_back();  // then resize: no argument goes through memory on the way
      Board& b = out->back();
      b.resize(static_cast<size_t>(placed));
      int k = 0;
      for (int w = 0; w < 3; ++w)
        for (u64 x = pick(w, q0, q1, q2); x; x &= x - 1) {
          int p = __builtin_ctzll(x);
          b[k].first = (w << 2) + (p >> 4);
          b[k].second = p & 15;
          ++k;
        }
    }
    return 1;
  }
  u64 dr0 = deadOf(o0, f0), dr1 = deadOf(o1, f1), dr2 = deadOf(o2, f2);
  u64 dc0 = deadOf(p0, t0), dc1 = deadOf(p1, t1), dc2 = deadOf(p2, t2);
  int segR = __builtin_popcountll(topOf(o0)) + __builtin_popcountll(topOf(o1)) + __builtin_popcountll(topOf(o2));
  int segC = __builtin_popcountll(topOf(p0)) + __builtin_popcountll(topOf(p1)) + __builtin_popcountll(topOf(p2));
  int rl = segR - __builtin_popcountll(dr0) - __builtin_popcountll(dr1) - __builtin_popcountll(dr2);
  int cl = segC - __builtin_popcountll(dc0) - __builtin_popcountll(dc1) - __builtin_popcountll(dc2);
  int ub = rl < cl ? rl : cl;
  if (placed + ub < target) return 0;
  // The segment with the fewest free cells, in the family that sets the bound: peel the first free cell off every
  // segment at once until one runs out.
  int lay = rl > cl ? 1 : 0;
  u64 x0 = lay ? t0 : f0, x1 = lay ? t1 : f1, x2 = lay ? t2 : f2;
  u64 y0 = lay ? p0 : o0, y1 = lay ? p1 : o1, y2 = lay ? p2 : o2;
  u64 d0 = lay ? dc0 : dr0, d1 = lay ? dc1 : dr1, d2 = lay ? dc2 : dr2;
  u64 c0 = x0, c1 = x1, c2 = x2;
  int pw = 0, pb = 0;
  for (;;) {
    c0 &= ~(((y0 ^ c0) + lowOf(y0)) & c0);
    c1 &= ~(((y1 ^ c1) + lowOf(y1)) & c1);
    c2 &= ~(((y2 ^ c2) + lowOf(y2)) & c2);
    u64 n0 = deadOf(y0, c0), n1 = deadOf(y1, c1), n2 = deadOf(y2, c2);
    if (u64 e = n0 & ~d0) { pw = 0; pb = __builtin_ctzll(e); break; }
    if (u64 e = n1 & ~d1) { pw = 1; pb = __builtin_ctzll(e); break; }
    if (u64 e = n2 & ~d2) { pw = 2; pb = __builtin_ctzll(e); break; }
    d0 = n0, d1 = n1, d2 = n2;
  }
  int line = (pw << 2) + (pb >> 4), topBit = pb & 15;  // the segment ends just below topBit in lane `line`
  uint32_t lane = laneOf(line, y0, y1, y2);
  uint32_t below = (1u << topBit) - 1, zeros = ~lane & below;
  uint32_t seg = zeros ? below & ~((2u << (31 - __builtin_clz(zeros))) - 1) : below;
  uint32_t cells = laneOf(line, x0, x1, x2) & seg;
  u64 total = 0;
  for (uint32_t m = cells; m; m &= m - 1) {
    int j = __builtin_ctz(m);
    int r = lay ? j : line, c = lay ? line : j;
    // The cells this queen attacks (herself too), in both layouts.
    u64 a0 = 0, a1 = 0, a2 = 0, b0 = 0, b1 = 0, b2 = 0;
    uint32_t rowRun = runAt(laneOf(r, o0, o1, o2), c), colRun = runAt(laneOf(c, p0, p1, p2), r);
    for (uint32_t z = rowRun; z; z &= z - 1) {
      int cc = __builtin_ctz(z);
      u64 bit = bitAt(r, cc), tb = bitAt(cc, r);
      if ((r >> 2) == 0) a0 |= bit; else if ((r >> 2) == 1) a1 |= bit; else a2 |= bit;
      if ((cc >> 2) == 0) b0 |= tb; else if ((cc >> 2) == 1) b1 |= tb; else b2 |= tb;
    }
    for (uint32_t z = colRun; z; z &= z - 1) {
      int rr = __builtin_ctz(z);
      u64 bit = bitAt(rr, c), tb = bitAt(c, rr);
      if ((rr >> 2) == 0) a0 |= bit; else if ((rr >> 2) == 1) a1 |= bit; else a2 |= bit;
      if ((c >> 2) == 0) b0 |= tb; else if ((c >> 2) == 1) b1 |= tb; else b2 |= tb;
    }
    for (int dir = 0; dir < 4; ++dir) {
      int dr = dir & 1 ? 1 : -1, dc = dir & 2 ? 1 : -1;
      for (int rr = r + dr, cc = c + dc; rr >= 0 && rr < n && cc >= 0 && cc < n; rr += dr, cc += dc) {
        if (!(laneOf(rr, o0, o1, o2) >> cc & 1)) break;  // a wall stops the diagonal
        u64 bit = bitAt(rr, cc), tb = bitAt(cc, rr);
        if ((rr >> 2) == 0) a0 |= bit; else if ((rr >> 2) == 1) a1 |= bit; else a2 |= bit;
        if ((cc >> 2) == 0) b0 |= tb; else if ((cc >> 2) == 1) b1 |= tb; else b2 |= tb;
      }
    }
    u64 qb = bitAt(r, c);
    total += go(f0 & ~a0, f1 & ~a1, f2 & ~a2, t0 & ~b0, t1 & ~b1, t2 & ~b2, (r >> 2) == 0 ? q0 | qb : q0,
                (r >> 2) == 1 ? q1 | qb : q1, (r >> 2) == 2 ? q2 | qb : q2, placed + 1, target, o0, o1, o2, p0, p1, p2,
                n, out);
  }
  // No queen in this segment: its family loses one live segment.
  int skipUb = lay ? (cl - 1 < rl ? cl - 1 : rl) : (rl - 1 < cl ? rl - 1 : cl);
  if (placed + skipUb >= target) {
    u64 a0 = 0, a1 = 0, a2 = 0, b0 = 0, b1 = 0, b2 = 0;
    for (uint32_t z = cells; z; z &= z - 1) {
      int j = __builtin_ctz(z);
      int r = lay ? j : line, c = lay ? line : j;
      u64 bit = bitAt(r, c), tb = bitAt(c, r);
      if ((r >> 2) == 0) a0 |= bit; else if ((r >> 2) == 1) a1 |= bit; else a2 |= bit;
      if ((c >> 2) == 0) b0 |= tb; else if ((c >> 2) == 1) b1 |= tb; else b2 |= tb;
    }
    total += go(f0 & ~a0, f1 & ~a1, f2 & ~a2, t0 & ~b0, t1 & ~b1, t2 & ~b2, q0, q1, q2, placed, target, o0, o1, o2, p0,
                p1, p2, n, out);
  }
  return total;
}

}  // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  Boards out;
  u64 o0 = 0, o1 = 0, o2 = 0, p0 = 0, p1 = 0, p2 = 0;  // cells that are not walls: rows as lanes, columns as lanes
  for (int r = 0; r < n; ++r)
    for (int c = 0; c < n; ++c)
      if (grid[r][c] != 'W') {
        u64 rb = bitAt(r, c), cb = bitAt(c, r);
        if ((r >> 2) == 0) o0 |= rb; else if ((r >> 2) == 1) o1 |= rb; else o2 |= rb;
        if ((c >> 2) == 0) p0 |= cb; else if ((c >> 2) == 1) p1 |= cb; else p2 |= cb;
      }
  int segR = __builtin_popcountll(topOf(o0)) + __builtin_popcountll(topOf(o1)) + __builtin_popcountll(topOf(o2));
  int segC = __builtin_popcountll(topOf(p0)) + __builtin_popcountll(topOf(p1)) + __builtin_popcountll(topOf(p2));
  for (int target = segR < segC ? segR : segC; target > 0; --target) {
    u64 count = go(o0, o1, o2, p0, p1, p2, 0, 0, 0, 0, target, o0, o1, o2, p0, p1, p2, n, nullptr);
    if (count) {
      out.reserve(static_cast<size_t>(count));
      go(o0, o1, o2, p0, p1, p2, 0, 0, 0, 0, target, o0, o1, o2, p0, p1, p2, n, &out);
      break;
    }
  }
  return out;
}
