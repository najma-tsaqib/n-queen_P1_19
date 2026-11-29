#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using Board = std::vector<std::pair<int, int>>;
using Boards = std::vector<Board>;

struct Geo {
  int n = 0, o = 0;
  uint32_t full = 0;
  uint16_t wall[13] = {};
  uint16_t seg[12][6] = {};
  uint8_t nseg[12] = {};
  uint8_t rowRem[13] = {}, colRem[13] = {}, dRem[13] = {}, aRem[13] = {};

  uint16_t open[13] = {}, low[13] = {}, top[13] = {};

  void build(const uint16_t* rows, const uint16_t* cols, int n_, int o_) {
    n = n_;
    o = o_;
    full = (1u << n) - 1;
    for (int r = 0; r < n; ++r) wall[r] = ((o & 2) ? cols : rows)[(o & 1) ? n - 1 - r : r];
    wall[n] = static_cast<uint16_t>(full);
    for (int r = n - 1; r >= 0; --r) {
      uint32_t fr = full & ~wall[r];
      for (uint32_t m = fr; m;) {
        uint32_t run = m & ~(m + (m & (0u - m)));
        seg[r][nseg[r]++] = static_cast<uint16_t>(run);
        m &= ~run;
      }
      open[r] = static_cast<uint16_t>(fr);
      low[r] = static_cast<uint16_t>(fr & ~(fr << 1));
      top[r] = static_cast<uint16_t>((fr + low[r]) & ~fr);
      uint32_t below = full & ~wall[r + 1];
      rowRem[r] = static_cast<uint8_t>(rowRem[r + 1] + nseg[r]);
      colRem[r] = static_cast<uint8_t>(colRem[r + 1] + __builtin_popcount(fr & ~below));
      dRem[r] = static_cast<uint8_t>(dRem[r + 1] + __builtin_popcount(fr & ~(below >> 1)));
      aRem[r] = static_cast<uint8_t>(aRem[r + 1] + __builtin_popcount(fr & ~((below << 1) & full)));
    }
  }

  int ubAt(int r, uint32_t c, uint32_t l, uint32_t d) const {
    int m = rowRem[r];
    int x = colRem[r] - __builtin_popcount(c);
    if (x < m) m = x;
    x = dRem[r] - __builtin_popcount(l);
    if (x < m) m = x;
    x = aRem[r] - __builtin_popcount(d);
    return x < m ? x : m;
  }
};

struct FailMemo {
  struct Slot {
    uint64_t a, b;
    uint32_t c;
    int32_t u;
  };
  std::vector<Slot> slot;
  uint32_t mask = 0, used = 0;
  void init(uint32_t cap) {
    slot.assign(cap, Slot{0, 0, 0, -1});
    mask = cap - 1;
    used = 0;
  }
  static uint32_t hash(uint64_t a, uint64_t b, uint32_t c) {
    return static_cast<uint32_t>(((a ^ (b * 0xC2B2AE3D27D4EB4Full) ^ c) * 0x9E3779B97F4A7C15ull) >> 40);
  }
  int get(uint64_t a, uint64_t b, uint32_t c) const {
    for (uint32_t i = hash(a, b, c) & mask;; i = (i + 1) & mask) {
      const Slot& e = slot[i];
      if (e.u < 0) return -1;
      if (e.a == a && e.b == b && e.c == c) return e.u;
    }
  }
  void put(uint64_t a, uint64_t b, uint32_t c, int u) {
    if ((used + 1) * 2 > slot.size()) {
      std::vector<Slot> old;
      old.swap(slot);
      init(static_cast<uint32_t>(old.size()) * 2);
      for (const Slot& e : old)
        if (e.u >= 0) {
          uint32_t i = hash(e.a, e.b, e.c) & mask;
          while (slot[i].u >= 0) i = (i + 1) & mask;
          slot[i] = e;
          ++used;
        }
    }
    for (uint32_t i = hash(a, b, c) & mask;; i = (i + 1) & mask) {
      Slot& e = slot[i];
      if (e.u < 0) {
        e = Slot{a, b, c, u};
        ++used;
        return;
      }
      if (e.a == a && e.b == b && e.c == c) {
        if (u < e.u) e.u = u;
        return;
      }
    }
  }
};

struct Store {
  std::vector<uint8_t> bytes;
  size_t len = 0;
};
void growStore(Store& s) { s.bytes.resize(s.bytes.size() * 2 + 256); }

struct Dfs {
  const Geo& G;
  Store& store;
  int best = 0, placed = 0;
  uint64_t records = 0;
  FailMemo* memo = nullptr;
  uint8_t future[13] = {};
  uint16_t segFree[13][6] = {};
  uint8_t cell[40] = {};

  Dfs(const Geo& g, Store& s) : G(g), store(s) {}

  template <bool kMemo>
  int row(int r, uint32_t cols, uint32_t ld, uint32_t rd) {
    if (r == G.n) {
      if (placed < best) return 0;
      if (placed > best) best = placed, store.len = 0;
      ++records;
      if (store.len + static_cast<size_t>(placed) > store.bytes.size()) {
        static void (*const grow[2])(Store&) = {growStore, growStore};
        grow[placed & 1](store);
      }
      uint8_t* p = store.bytes.data() + store.len;
      for (int i = 0; i < placed; ++i) p[i] = cell[i];
      store.len += static_cast<size_t>(placed);
      return 0;
    }
    uint32_t avail = G.open[r] & ~(cols | ld | rd);

    int left = G.nseg[r] - __builtin_popcount(((G.open[r] ^ avail) + G.low[r]) & G.top[r]);
    int live = 0;
    uint16_t freeAt[13];
    uint32_t c = cols, l = ld, d = rd;
    int rr = r + 1;
    for (; rr < G.n; ++rr) {
      uint32_t w = G.wall[rr];
      c &= ~w;
      l = (l << 1) & ~w & G.full;
      d = (d >> 1) & ~w;
      if (!(c | l | d)) {
        live += G.rowRem[rr];
        break;
      }
      uint32_t av = G.open[rr] & ~(c | l | d);
      if (kMemo) freeAt[rr] = static_cast<uint16_t>(av);
      live += G.nseg[rr] - __builtin_popcount(((G.open[rr] ^ av) + G.low[rr]) & G.top[rr]);
    }
    if (placed + left + live < best) return left + live;
    future[r] = static_cast<uint8_t>(live);
    int k = 0;
    for (int s = 0; s < G.nseg[r]; ++s)
      if (uint32_t v = avail & G.seg[r][s]) segFree[r][k++] = static_cast<uint16_t>(v);
    if (kMemo && r > 0 && r + 2 < G.n) {

      for (; rr < G.n; ++rr) freeAt[rr] = G.open[rr];
      freeAt[r] = static_cast<uint16_t>(avail);
      uint64_t ka = static_cast<uint64_t>(r) << 60, kb = 0;
      uint32_t kc = 0;
      for (int i = r, sh = 0; i < G.n; ++i, sh += 12) {
        uint64_t v = freeAt[i];
        if (sh < 60) ka |= v << sh;
        else if (sh < 120) kb |= v << (sh - 60);
        else kc = static_cast<uint32_t>(v);
      }
      int u = memo->get(ka, kb, kc);
      if (u >= 0 && best - placed > u) return u;
      if (r + 3 < G.n) {

        uint64_t va = static_cast<uint64_t>(r + 1) << 60, vb = 0;
        uint32_t vc = 0;
        for (int i = r + 1, sh = 0; i < G.n; ++i, sh += 12) {
          uint64_t v = freeAt[i];
          if (sh < 60) va |= v << sh;
          else if (sh < 120) vb |= v << (sh - 60);
          else vc = static_cast<uint32_t>(v);
        }
        int u0 = memo->get(va, vb, vc);
        if (u0 >= 0 && placed + left + u0 < best) {
          memo->put(ka, kb, kc, left + u0);
          return left + u0;
        }
      }
      uint64_t before = records;
      int got = segment<kMemo>(r, 0, k, 0, cols, ld, rd);
      if (records == before) memo->put(ka, kb, kc, got);
      return got;
    }
    return segment<kMemo>(r, 0, k, 0, cols, ld, rd);
  }

  template <bool kMemo>
  int segment(int r, int i, int k, uint32_t S, uint32_t cols, uint32_t ld, uint32_t rd) {
    if (i == k) {
      uint32_t w = G.wall[r + 1];
      return row<kMemo>(r + 1, (cols | S) & ~w, ((ld | S) << 1) & ~w & G.full, ((rd | S) >> 1) & ~w);
    }
    int left = k - i;
    if (placed + left + future[r] < best) return left + future[r];
    int most = 0;
    for (uint32_t cand = segFree[r][i]; cand; cand &= cand - 1) {
      uint32_t b = cand & (0u - cand);
      cell[placed++] = static_cast<uint8_t>(r << 4 | __builtin_ctz(b));
      int v = 1 + segment<kMemo>(r, i + 1, k, S | b, cols, ld, rd);
      --placed;
      if (v > most) most = v;
    }
    int v = left - 1 + future[r];
    if (placed + v >= best) v = segment<kMemo>(r, i + 1, k, S, cols, ld, rd);
    return v > most ? v : most;
  }
};

void expandBeam(const Geo& G, int r, uint32_t avail, int s, uint32_t S, int k, uint64_t st, int gv,
                std::vector<std::pair<uint64_t, int>>& nxt) {
  while (s < G.nseg[r] && !(avail & G.seg[r][s])) ++s;
  if (s == G.nseg[r]) {
    uint32_t w = G.wall[r + 1], c = st & 0xFFF, l = (st >> 12) & 0xFFF, d = (st >> 24) & 0xFFF;
    uint64_t ns = static_cast<uint64_t>((c | S) & ~w) | (static_cast<uint64_t>(((l | S) << 1) & ~w & G.full) << 12) |
                  (static_cast<uint64_t>(((d | S) >> 1) & ~w) << 24);
    nxt.push_back({ns, gv + k});
    return;
  }
  for (uint32_t cand = avail & G.seg[r][s]; cand; cand &= cand - 1)
    expandBeam(G, r, avail, s + 1, S | (cand & (0u - cand)), k + 1, st, gv, nxt);
  expandBeam(G, r, avail, s + 1, S, k, st, gv, nxt);
}
int beamBound(const Geo& G) {
  const size_t width = 48;
  std::vector<std::pair<uint64_t, int>> cur{{0, 0}}, nxt;
  int score[80];
  for (int r = 0; r < G.n; ++r) {
    nxt.clear();
    for (auto& sg : cur) {
      uint64_t st = sg.first;
      uint32_t avail = G.open[r] & ~(static_cast<uint32_t>(st & 0xFFF) | static_cast<uint32_t>((st >> 12) & 0xFFF) |
                                     static_cast<uint32_t>(st >> 24));
      expandBeam(G, r, avail, 0, 0, 0, st, sg.second, nxt);
    }
    if (nxt.size() <= width) {
      cur.swap(nxt);
      continue;
    }

    for (int& x : score) x = 0;
    auto sc = [&](const std::pair<uint64_t, int>& p) {
      if (r + 1 == G.n) return p.second;
      return p.second + G.ubAt(r + 1, p.first & 0xFFF, (p.first >> 12) & 0xFFF, (p.first >> 24) & 0xFFF);
    };
    for (auto& p : nxt) ++score[sc(p)];
    int thr = 79;
    size_t taken = 0;
    while (thr > 0 && taken + score[thr] <= width) taken += score[thr--];
    cur.clear();
    size_t atThr = width - taken;
    for (auto& p : nxt) {
      int v = sc(p);
      if (v > thr) cur.push_back(p);
      else if (v == thr && atThr) cur.push_back(p), --atThr;
    }
  }
  int b = 0;
  for (auto& p : cur) b = p.second > b ? p.second : b;
  return b;
}
int noBeam(const Geo&) { return 0; }

void startMemo(FailMemo& m) { m.init(1 << 12); }
void noMemo(FailMemo&) {}

int dfsOrientation(const uint16_t* rows, const uint16_t* cols, int n) {
  static const uint32_t kWeight[12] = {1000000, 1105000, 1221025, 1349233, 1490902, 1647447, 1820429, 2011574, 2222789, 2456182, 2714081, 2999059};
  int bestO = 0;
  uint64_t bestCost = 0;
  for (int o = 0; o < 4; ++o) {
    uint64_t cost = 0;
    for (int r = 0; r < n; ++r) {
      uint64_t w = kWeight[r];
      uint32_t fr = ((1u << n) - 1) & ~static_cast<uint32_t>(((o & 2) ? cols : rows)[(o & 1) ? n - 1 - r : r]);
      cost += w * static_cast<uint64_t>(__builtin_popcount(fr & ~(fr << 1)));
    }
    if (o == 0 || cost < bestCost) bestCost = cost, bestO = o;
  }
  return bestO;
}

struct B3 { uint64_t w[3]; };
inline uint32_t laneOf(const B3& b, int r) { return static_cast<uint32_t>(b.w[r >> 2] >> ((r & 3) << 4)) & 0xFFFu; }
inline void setBit(B3& b, int r, int c) { b.w[r >> 2] |= 1ull << (((r & 3) << 4) + c); }

struct BMemo {
  struct Slot { uint64_t a, b, c; int32_t u; int32_t pad; };
  std::vector<Slot> slot; uint32_t mask = 0, used = 0;
  void init(uint32_t cap) { slot.assign(cap, Slot{0, 0, 0, -1, 0}); mask = cap - 1; used = 0; }
  static uint32_t hash(const B3& k) { return static_cast<uint32_t>(((k.w[0] ^ (k.w[1] * 0xC2B2AE3D27D4EB4Full) ^ (k.w[2] * 0x165667B19E3779F9ull)) * 0x9E3779B97F4A7C15ull) >> 38); }
  int get(const B3& k) const {
    for (uint32_t i = hash(k) & mask;; i = (i + 1) & mask) { const Slot& e = slot[i]; if (e.u < 0) return -1; if (e.a == k.w[0] && e.b == k.w[1] && e.c == k.w[2]) return e.u; }
  }
  void put(const B3& k, int u) {
    if ((used + 1) * 2 > slot.size()) {
      std::vector<Slot> old; old.swap(slot); init(static_cast<uint32_t>(old.size()) * 2);
      for (const Slot& e : old) if (e.u >= 0) { B3 kk{{e.a, e.b, e.c}}; uint32_t i = hash(kk) & mask; while (slot[i].u >= 0) i = (i + 1) & mask; slot[i] = e; ++used; }
    }
    for (uint32_t i = hash(k) & mask;; i = (i + 1) & mask) { Slot& e = slot[i]; if (e.u < 0) { e = Slot{k.w[0], k.w[1], k.w[2], u, 0}; ++used; return; } if (e.a == k.w[0] && e.b == k.w[1] && e.c == k.w[2]) { if (u < e.u) e.u = u; return; } }
  }
};

const int kMemoMin = 4;
struct BitSearch {
  int n = 0;
  uint32_t full = 0;

  uint64_t O[2][3] = {}, L[2][3] = {}, T[2][3] = {};
  int segTotal[2] = {};
  uint64_t segByTop[2][3][64] = {};
  B3 att[2][192];
  Store* store = nullptr;
  int best = 0, placed = 0;
  uint64_t records = 0, nodes = 0;
  BMemo* memo = nullptr;
  uint8_t cell[48] = {};

  void build(const uint16_t* wallRows, int n_) {
    n = n_; full = (1u << n) - 1;
    auto isWall = [&](int r, int c) { return (wallRows[r] >> c & 1) != 0; };
    for (int lay = 0; lay < 2; ++lay)
      for (int i = 0; i < n; ++i) {
        uint32_t fr = 0;
        for (int j = 0; j < n; ++j) if (!(lay ? isWall(j, i) : isWall(i, j))) fr |= 1u << j;
        int w = i >> 2, sh = (i & 3) << 4;
        uint32_t lo = fr & ~(fr << 1), tp = (fr + lo) & ~fr;
        O[lay][w] |= static_cast<uint64_t>(fr) << sh;
        L[lay][w] |= static_cast<uint64_t>(lo) << sh;
        T[lay][w] |= static_cast<uint64_t>(tp) << sh;
        for (uint32_t m = fr; m;) {
          uint32_t run = m & ~(m + (m & (0u - m)));
          uint32_t above = (run + (run & (0u - run))) & ~run;
          segByTop[lay][w][sh + __builtin_ctz(above)] = static_cast<uint64_t>(run) << sh;
          ++segTotal[lay];
          m &= ~run;
        }
      }
    static const int dr[8] = {0, 0, 1, -1, 1, 1, -1, -1}, dc[8] = {1, -1, 0, 0, 1, -1, 1, -1};
    for (int r = 0; r < n; ++r)
      for (int c = 0; c < n; ++c) {
        B3 a{{0, 0, 0}}, t{{0, 0, 0}};
        if (!isWall(r, c)) {
          setBit(a, r, c); setBit(t, c, r);
          for (int k = 0; k < 8; ++k)
            for (int rr = r + dr[k], cc = c + dc[k]; rr >= 0 && rr < n && cc >= 0 && cc < n && !isWall(rr, cc); rr += dr[k], cc += dc[k]) { setBit(a, rr, cc); setBit(t, cc, rr); }
        }
        att[0][r << 4 | c] = a; att[1][r << 4 | c] = t;
      }
  }

  int search(const B3& f, const B3& t) {
    ++nodes;
    if (!(f.w[0] | f.w[1] | f.w[2])) {
      if (placed < best) return 0;
      if (placed > best) best = placed, store->len = 0;
      ++records;
      if (store->len + static_cast<size_t>(placed) > store->bytes.size()) growStore(*store);
      for (int i = 0; i < placed; ++i) store->bytes[store->len + i] = cell[i];
      store->len += static_cast<size_t>(placed);
      return 0;
    }
    uint64_t dR[3], dC[3];
    for (int w = 0; w < 3; ++w) {
      dR[w] = ((O[0][w] ^ f.w[w]) + L[0][w]) & T[0][w];
      dC[w] = ((O[1][w] ^ t.w[w]) + L[1][w]) & T[1][w];
    }
    int rl = segTotal[0] - __builtin_popcountll(dR[0]) - __builtin_popcountll(dR[1]) - __builtin_popcountll(dR[2]);
    int cl = segTotal[1] - __builtin_popcountll(dC[0]) - __builtin_popcountll(dC[1]) - __builtin_popcountll(dC[2]);
    int ub = rl < cl ? rl : cl;
    if (placed + ub < best) return ub;
    bool useMemo = memo && rl >= kMemoMin;
    if (useMemo) {
      int u = memo->get(f);
      if (u >= 0 && best - placed > u) return u;
    }

    int lay = rl > cl ? 1 : 0;
    const B3& x = lay ? t : f;
    uint64_t cur[3] = {x.w[0], x.w[1], x.w[2]};
    uint64_t dead[3] = {lay ? dC[0] : dR[0], lay ? dC[1] : dR[1], lay ? dC[2] : dR[2]};
    int pw = 0, pb = 0;
    for (;;) {
      uint64_t nd[3], ex = 0;
      for (int w = 0; w < 3; ++w) {
        uint64_t first = ((O[lay][w] ^ cur[w]) + L[lay][w]) & cur[w];
        cur[w] &= ~first;
        nd[w] = ((O[lay][w] ^ cur[w]) + L[lay][w]) & T[lay][w];
      }
      for (int w = 0; w < 3; ++w)
        if ((ex = nd[w] & ~dead[w])) { pw = w; pb = __builtin_ctzll(ex); break; }
      if (ex) break;
      for (int w = 0; w < 3; ++w) dead[w] = nd[w];
    }
    uint64_t segCells = segByTop[lay][pw][pb], cells = x.w[pw] & segCells;
    uint64_t before = records;
    int most = 0;
    B3 rmF = f, rmT = t;
    for (uint64_t y = cells; y; y &= y - 1) {
      int p = __builtin_ctzll(y), i = (pw << 2) + (p >> 4), j = p & 15;
      int r = lay ? j : i, c = lay ? i : j;
      rmF.w[r >> 2] &= ~(1ull << (((r & 3) << 4) + c));
      rmT.w[c >> 2] &= ~(1ull << (((c & 3) << 4) + r));
      const B3& a = att[0][r << 4 | c]; const B3& at = att[1][r << 4 | c];
      B3 f2{{f.w[0] & ~a.w[0], f.w[1] & ~a.w[1], f.w[2] & ~a.w[2]}}, t2{{t.w[0] & ~at.w[0], t.w[1] & ~at.w[1], t.w[2] & ~at.w[2]}};
      cell[placed++] = static_cast<uint8_t>(r << 4 | c);
      int v = 1 + search(f2, t2);
      --placed;
      if (v > most) most = v;
    }

    int skipUb = lay ? (cl - 1 < rl ? cl - 1 : rl) : (rl - 1 < cl ? rl - 1 : cl);
    int vs = skipUb;
    if (placed + skipUb >= best) vs = search(rmF, rmT);
    if (vs > most) most = vs;
    if (useMemo && records == before) memo->put(f, most);
    return most;
  }
};

void unpack(const Geo& G, const Store& s, int q, Boards& out) {
  size_t count = q > 0 ? s.len / static_cast<size_t>(q) : 0;
  out.resize(count);
  const uint8_t* p = s.bytes.data();
  for (size_t i = 0; i < count; ++i, p += q) {
    Board& b = out[i];
    b.resize(static_cast<size_t>(q));
    for (int j = 0; j < q; ++j) {
      int rr = p[j] >> 4, cc = p[j] & 15;
      if (G.o & 1) rr = G.n - 1 - rr;
      b[j] = (G.o & 2) ? std::pair<int, int>{cc, rr} : std::pair<int, int>{rr, cc};
    }
  }
}

void runBits(const uint16_t* rows, const uint16_t* cols, int n, int walls, Boards& out) {
  (void)walls;
  Geo G;
  G.build(rows, cols, n, 0);
  Store store;
  store.bytes.resize(4096);
  std::vector<BitSearch> holder(1);
  BitSearch& S = holder[0];
  S.build(rows, n);
  S.store = &store;
  BMemo memo;
  memo.init(1 << 12);
  S.memo = &memo;
  B3 f{{0, 0, 0}}, t{{0, 0, 0}};
  for (int r = 0; r < n; ++r)
    for (int c = 0; c < n; ++c)
      if (!(rows[r] >> c & 1)) setBit(f, r, c), setBit(t, c, r);
  int ub = G.ubAt(0, 0, 0, 0);
  static int (*const beam[2])(const Geo&) = {noBeam, beamBound};
  int lo = beam[n >= 10](G);
  if (n >= 10 && ub - lo <= 5) {
    for (int target = ub; target >= lo; --target) {
      S.best = target;
      store.len = 0;
      S.search(f, t);
      if (store.len) break;
    }
  } else {
    S.best = lo;
    S.search(f, t);
  }
  Geo I;
  I.n = n;
  unpack(I, store, S.best, out);
}

void runDfs(const uint16_t* rows, const uint16_t* cols, int n, int walls, Boards& out) {
  Geo G;
  G.build(rows, cols, n, dfsOrientation(rows, cols, n));
  Store store;
  store.bytes.resize(4096);
  Dfs d(G, store);
  int ub = G.ubAt(0, 0, 0, 0);
  bool big = n >= 10;
  static int (*const beam[2])(const Geo&) = {noBeam, beamBound};
  int lo = beam[big](G);

  bool useMemo = big && 2 * walls >= 3 * n;
  FailMemo fm;
  static void (*const memoStart[2])(FailMemo&) = {noMemo, startMemo};
  memoStart[useMemo](fm);
  d.memo = &fm;
  static int (Dfs::*const search[2])(int, uint32_t, uint32_t, uint32_t) = {&Dfs::row<false>, &Dfs::row<true>};
  auto go = search[useMemo];
  if (big && ub - lo <= 5) {

    for (int t = ub; t >= lo; --t) {
      d.best = t;
      store.len = 0;
      (d.*go)(0, 0, 0, 0);
      if (store.len) break;
    }
  } else {
    d.best = lo;
    (d.*go)(0, 0, 0, 0);
  }
  unpack(G, store, d.best, out);
}

struct Normal {
  int n;
  uint32_t full;
  Store& store;
  uint8_t col[16];
  void go(int r, uint32_t cols, uint32_t ld, uint32_t rd, uint32_t row1) {
    if (r == n) {
      if (store.len + 2 * static_cast<size_t>(n) > store.bytes.size()) {
        static void (*const grow[2])(Store&) = {growStore, growStore};
        grow[r & 1](store);
      }
      uint8_t* p = store.bytes.data() + store.len;
      for (int i = 0; i < n; ++i) p[i] = static_cast<uint8_t>(i << 4 | col[i]), p[n + i] = static_cast<uint8_t>(i << 4 | (n - 1 - col[i]));
      store.len += 2 * static_cast<size_t>(n);
      return;
    }
    uint32_t avail = full & ~(cols | ld | rd);
    if (r == 1) avail &= row1;
    while (avail) {
      uint32_t b = avail & (0u - avail);
      avail ^= b;
      col[r] = static_cast<uint8_t>(__builtin_ctz(b));
      go(r + 1, cols | b, ((ld | b) << 1) & full, (rd | b) >> 1, row1);
    }
  }
};

void runNormal(const uint16_t*, const uint16_t*, int n, int, Boards& out) {
  Store store;
  store.bytes.resize(4096);
  Normal s{n, (1u << n) - 1, store, {}};
  uint32_t half = (1u << (n / 2)) - 1;
  for (uint32_t m = half; m; m &= m - 1) {
    uint32_t b = m & (0u - m);
    s.col[0] = static_cast<uint8_t>(__builtin_ctz(b));
    s.go(1, b, (b << 1) & s.full, b >> 1, s.full);
  }
  if (n & 1) {
    uint32_t b = 1u << (n / 2);
    s.col[0] = static_cast<uint8_t>(n / 2);
    s.go(1, b, (b << 1) & s.full, b >> 1, half);
  }
  Geo G;
  G.n = n;
  unpack(G, store, n, out);
}

}

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  Boards out;
  uint16_t rows[12] = {}, cols[12] = {};
  int walls = 0;
  for (int r = 0; r < n; ++r)
    for (int c = 0; c < n; ++c)
      if (grid[r][c] == 'W') rows[r] |= static_cast<uint16_t>(1u << c), cols[c] |= static_cast<uint16_t>(1u << r), ++walls;

  int maxBits = n == 10 ? 30 : n == 11 ? 26 : 27;
  int method = walls == 0 && n >= 4 ? 0 : (n >= 8 && (n <= 9 || (walls >= 4 && walls <= maxBits))) ? 2 : 1;
  using Runner = void (*)(const uint16_t*, const uint16_t*, int, int, Boards&);
  static const Runner run[3] = {runNormal, runDfs, runBits};
  run[method](rows, cols, n, walls, out);
  return out;
}
