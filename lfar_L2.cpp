// lfar_L1.cpp -- "learned FAR" non-halting decider for 2-state 6-symbol Turing machines, single self-contained file.
// This is the decider of sweep L1_lfar (2026-12-13) over the public BB(2,6) list of 389,503 holdouts.
//
// BUILD   g++ -O3 -march=native -o lfar_L1 lfar_L1.cpp            (g++ with C++17; no libraries)
// RUN     ./lfar_L1 --list=holdouts.txt --out=results.tsv          (defaults below ARE the sweep parameters)
//         two cores: run twice with --part=0 --nparts=2 and --part=1 --nparts=2 and separate --out files
//
// PARAMETERS USED IN THE SWEEP (identical for every machine; all are the built-in defaults)
//   --levels=16:6,28:12,22:9,36:14,16:2:1:1:20000,24:4:1:1:30000,40:2:1:1:30000,60:3:1:1:60000,32:8:1:1:30000,80:4:1:1:60000
//   --steps=100000
//   --levels2=22:9,28:12,36:14
//   --steps2=1500000
//   --nmax=200
//   --fill=sink
//
//   levels    W:h[:mode[:period[:cap]]], tried in this order, both tape orientations each, until one certificate verifies.
//             W = only configurations of width <= W are used; h = look-ahead length;
//             mode 0 = merge two tape prefixes iff they occur with the same completions of length <= h (Myhill-Nerode);
//             mode 1 = "k-tails": merge iff followed by the same sets of next h cells (head and state marked);
//             period = keep prefix length mod period in the merge key (1 = off); cap = use only the first `cap` configurations (0 = all).
//   steps     length of the first sample (it also stops when the visited tape exceeds the largest W in `levels`).
//   levels2, steps2
//             second stage, only for narrow-tape machines: run if the first sample ended on the step cap, not the width cap.
//   nmax      maximum number of learned DFA states (the sink state is added on top).
//   fill      transitions never seen in the sample go to one absorbing extra state ("sink").
//
// OUTPUT  TSV: id  status  sample_steps  cpu_ms  info  $      (id = 0-based line number in --list)
//   status N = proved never to halt; info holds the certificate: mirror, n and dfa=<n rows of 6 next states, rows split by '|'>.
//   status U = undecided.   status H = halted while being sampled.
//
// SOUNDNESS  Only verify() matters; the learning step is a heuristic. verify() builds the least NFA over (DFA state, head state)
//   plus HALT that is closed under Turing-machine predecessors and rejects the certificate if the blank start is accepted.
//
// Idea: standard FAR (finite automata reduction) proves a machine never halts if there is a DFA reading one side of the tape for
// which the induced NFA closure does not accept the blank start configuration. Enumerating DFAs is hopeless beyond ~5 states with
// 6 symbols; here the DFA is LEARNED from the machine's own run instead: configurations seen in the first steps are collected, and
// two tape prefixes (read from the far end towards the head) are merged iff they were seen with the same set of completions of
// length <= h (Myhill-Nerode residuals). mode 0 = that rule (tapes of width <= W); mode 1 = "k-tails": two prefixes merge iff
// they were followed by the same sets of next-h cells (head/state marked). period p>1 keeps prefix length mod p in the state. The learned DFA is then verified exactly. Learning is only a heuristic: a "N" result
// rests solely on the verification (re-checkable from the certificate with verify_lfar.py).
//

#include <bits/stdc++.h>
#include <signal.h>
#include <time.h>
using namespace std;
typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8; typedef int8_t i8;

// ---- minimal support code (from the suite's common.h) ----
struct TM { i8 w[12], d[12], n[12]; };          // index state*6+symbol; n<0 => undefined (halt); d=+1 right, -1 left
static bool parseTM(const string& line, TM& m) {
  if (line.size() != 37 || line[18] != '_') return false;
  for (int s = 0; s < 2; s++) for (int a = 0; a < 6; a++) {
    const char* p = line.c_str() + s * 19 + a * 3; int i = s * 6 + a;
    if (p[0] == '-') { m.w[i] = 0; m.d[i] = 1; m.n[i] = -1; }
    else { m.w[i] = p[0] - '0'; m.d[i] = (p[1] == 'R') ? 1 : -1; m.n[i] = p[2] - 'A'; }
  }
  return true;
}
struct Args {                                   // --key=value arguments; numbers may be written 1e5 or 2^20
  map<string, string> kv;
  void parse(int argc, char** argv, int from) { for (int i = from; i < argc; i++) { string a = argv[i]; if (a.rfind("--", 0) == 0) a = a.substr(2); size_t e = a.find('='); if (e == string::npos) kv[a] = "1"; else kv[a.substr(0, e)] = a.substr(e + 1); } }
  string s(const string& k, const string& d = "") const { auto it = kv.find(k); return it == kv.end() ? d : it->second; }
  double dbl(const string& k, double d) const { auto it = kv.find(k); if (it == kv.end()) return d; const string& v = it->second; size_t c = v.find('^'); if (c != string::npos) return pow(atof(v.substr(0, c).c_str()), atof(v.substr(c + 1).c_str())); return atof(v.c_str()); }
  uint64_t u(const string& k, uint64_t d) const { return (uint64_t)dbl(k, (double)d); }
  int i(const string& k, int d) const { return (int)dbl(k, d); }
};
static double cpuMs() { timespec ts; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts); return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6; }
static volatile sig_atomic_t g_stop = 0;
static void onsig(int) { g_stop = 1; }

static inline u64 mix(u64 x) { x += 0x9E3779B97F4A7C15ULL; x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL; x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL; return x ^ (x >> 31); }

// ------------------------------------------------------------------------------------------------ sampling
struct Cfg { u32 off; uint16_t nl, nr; u8 q, s; };
enum { R_STEP = 0, R_WIDTH = 1, R_BYTES = 2, R_HALT = 3 };
struct Sample { vector<u8> a; vector<Cfg> c; vector<u64> seen; vector<u32> usedIdx; u64 mask = 0; u64 steps = 0; bool halted = false; int reason = R_STEP; };

static void sample(const TM& m, int maxw, u64 maxsteps, u64 maxbytes, Sample& S) {
  S.a.clear(); S.c.clear(); S.halted = false; S.reason = R_STEP;
  size_t hsz = 1; while (hsz < 2 * maxsteps + 16) hsz <<= 1;
  if (S.seen.size() != hsz) { S.seen.assign(hsz, 0); S.usedIdx.clear(); } else { for (u32 i : S.usedIdx) S.seen[i] = 0; S.usedIdx.clear(); }
  S.mask = S.seen.size() - 1;
  vector<u8> t(2 * maxw + 20, 0); int p = maxw + 10, lo = p, hi = p, q = 0; u64 step = 0;
  int lnz = p + 1, rnz = p - 1;   // bounds of the nonzero cells (maintained lazily)
  for (; step < maxsteps; step++) {
    while (lnz <= hi && !t[lnz]) lnz++; while (rnz >= lo && !t[rnz]) rnz--;
    int l0 = min(lnz, p), r0 = max(rnz, p);
    int nl = p - l0, nr = r0 - p; u8 s = t[p];
    u64 h = mix(((u64)q << 40) ^ ((u64)s << 32) ^ ((u64)nl << 16) ^ (u64)nr);
    for (int i = l0; i < p; i++) h = (h ^ t[i]) * 0x100000001B3ULL;
    for (int i = p + 1; i <= r0; i++) h = (h ^ (t[i] + 8)) * 0x100000001B3ULL;
    h = mix(h) | 1;
    u64 j = h & S.mask; while (S.seen[j] && S.seen[j] != h) j = (j + 1) & S.mask;
    if (!S.seen[j]) {
      S.seen[j] = h; S.usedIdx.push_back((u32)j); Cfg c{(u32)S.a.size(), (uint16_t)nl, (uint16_t)nr, (u8)q, s};
      S.a.insert(S.a.end(), t.begin() + l0, t.begin() + p); S.a.insert(S.a.end(), t.begin() + p + 1, t.begin() + r0 + 1); S.c.push_back(c);
      if (S.a.size() > maxbytes) { S.reason = R_BYTES; break; }
    }
    int k = q * 6 + s; if (m.n[k] < 0) { S.halted = true; S.reason = R_HALT; break; }
    u8 w = m.w[k]; t[p] = w; if (w) { if (p < lnz) lnz = p; if (p > rnz) rnz = p; }
    p += m.d[k]; q = m.n[k];
    if (p < lo) lo = p; if (p > hi) hi = p;
    if (hi - lo + 1 > maxw) { S.reason = R_WIDTH; break; }
  }
  S.steps = step;
}

// ------------------------------------------------------------------------------------------------ learning
struct Node { int ch[6]; u64 sig; u32 cnt; int depth; };
struct PairSet {   // open-addressing set of 64-bit keys (dedupes (prefix, item) pairs in the k-tails mode)
  vector<u64> t; vector<u32> used; size_t mask = 0;
  void clear() { if (t.empty()) { t.assign(1 << 14, 0); mask = t.size() - 1; } for (u32 i : used) t[i] = 0; used.clear(); }
  bool insert(u64 k) { k |= 1; size_t j = k & mask; while (t[j]) { if (t[j] == k) return false; j = (j + 1) & mask; } t[j] = k; used.push_back(j); if (used.size() * 2 > t.size()) grow(); return true; }
  void grow() { vector<u64> old; for (u32 i : used) old.push_back(t[i]); t.assign(t.size() * 2, 0); mask = t.size() - 1; used.clear(); for (u64 k : old) { size_t j = k & mask; while (t[j]) j = (j + 1) & mask; t[j] = k; used.push_back(j); } }
};

// returns false if the DFA would need more than nmax states.  delta: n*6, -1 = never observed
static bool learn(const Sample& S, int mirror, int W, int h, int mode, int per, int cap, int nmax, vector<Node>& T, vector<int>& delta, int& n) {
  int maxk = mode == 1 ? W - 1 : W - h; if (maxk < 1) return false;
  static PairSet seenPairs; if (mode == 1) seenPairs.clear();
  T.clear(); T.push_back(Node{{0, 0, 0, 0, 0, 0}, 0, 0, 0});
  vector<u8> A, B; static vector<int> path; static vector<u8> prevA; int prevKmax = -1; prevA.clear();
  size_t used = cap > 0 ? min((size_t)cap, S.c.size()) : S.c.size();   // cap = use only the first `cap` distinct configurations
  for (size_t ci = 0; ci < used; ci++) {
    const Cfg& c = S.c[ci];
    const u8* L = S.a.data() + c.off; const u8* R = L + c.nl;
    if (c.nl + 1 + c.nr > W) continue;
    A.clear(); B.clear(); B.push_back(c.s);
    if (!mirror) { A.assign(L, L + c.nl); B.insert(B.end(), R, R + c.nr); }
    else { for (int i = c.nr - 1; i >= 0; i--) A.push_back(R[i]); for (int i = c.nl - 1; i >= 0; i--) B.push_back(L[i]); }
    while (!B.empty() && !B.back()) B.pop_back();
    int na = A.size(), nb = B.size();
    int kmin = mode == 1 ? 0 : max(0, na + nb - h), kmax = min(na, maxk); if (kmin > kmax) continue;
    // prefix sharing: consecutive configurations share most of the far-end prefix, so reuse the previous trie path
    if ((int)path.size() < W + 2) path.resize(W + 2);
    int k0 = 0; { int lim = min(min(na, (int)prevA.size()), min(kmax, prevKmax)); while (k0 < lim && A[k0] == prevA[k0]) k0++; }
    path[0] = 0;
    for (int k = k0; k < kmax; k++) {
      int u = path[k], v = T[u].ch[A[k]];
      if (!v) { v = T.size(); T.push_back(Node{{0, 0, 0, 0, 0, 0}, 0, 0, k + 1}); T[u].ch[A[k]] = v; }
      path[k + 1] = v;
    }
    prevA = A; prevKmax = kmax;
    if (mode == 1) {          // k-tails: the next h cells towards (and past) the head, not the whole remainder of the tape
      for (int k = 0; k <= kmax; k++) {
        u64 x = 0x1234567; int left = h, i = k;
        for (; i < na && left > 0; i++, left--) x = mix(x * 7 + A[i] + 1);
        if (left > 0) { x = mix(x ^ (0xABCD00ULL + c.q)); int j = 0; for (; j < nb && left > 0; j++, left--) x = mix(x * 7 + B[j] + 1); if (left > 0) x = mix(x ^ 0xEEEEULL); }
        u64 y = mix(x); Node& N = T[path[k]];
        if (seenPairs.insert(mix(y ^ mix(path[k] + 1)))) { N.sig += y; N.cnt++; }
      }
      continue;
    }
    u64 x = mix(mode == 2 ? 1 : c.q + 1); for (int i = nb - 1; i >= 0; i--) x = mix(x * 7 + B[i] + 1);
    x = mix(x ^ 0x55555555ULL);
    for (int k = na; k >= kmin; k--) {
      if (k <= kmax) { T[path[k]].sig += mix(x); T[path[k]].cnt++; }
      if (k) x = mix(x * 7 + A[k - 1] + 1);
    }
  }
  unordered_map<u64, int> st; vector<int> rep{0}; st.reserve(512); st[(mix(T[0].sig) ^ T[0].cnt) + mix(0x777ULL) * (per > 1)] = 0; delta.clear();
  for (size_t i = 0; i < rep.size(); i++) {
    for (int c = 0; c < 6; c++) {
      if (i == 0 && c == 0) { delta.push_back(0); continue; }
      int v = T[rep[i]].ch[c];
      if (!v || !T[v].cnt) { delta.push_back(-1); continue; }
      u64 key = (mix(T[v].sig) ^ T[v].cnt) + mix(0x777ULL + T[v].depth % per) * (per > 1);
      auto it = st.find(key);
      if (it == st.end()) {
        if ((int)rep.size() >= nmax) return false;
        it = st.emplace(key, (int)rep.size()).first; rep.push_back(v);
      }
      delta.push_back(it->second);
    }
  }
  n = rep.size();
  return true;
}

// ------------------------------------------------------------------------------------------------ verification
// TM m is given in the frame of the DFA (mirrored if needed): the DFA reads the tape LEFT of the head from the far left.
// NFA states (dfa state d, head state q) = 2d+q, plus HALT = 2n.  R[s][i] = successor set of NFA state i on symbol s.
static bool verify(const TM& m, const int* delta, int n) {
  if (delta[0] != 0) return false;
  int N = 2 * n + 1, HALT = 2 * n, W = (N + 63) / 64;
  static vector<u64> R, v, a; R.assign((size_t)6 * N * W, 0); v.assign(W, 0); a.assign(W, 0);
  auto row = [&](int s, int i) { return R.data() + ((size_t)s * N + i) * W; };
  auto setb = [](u64* p, int i) { p[i >> 6] |= 1ULL << (i & 63); };
  for (int s = 0; s < 6; s++) setb(row(s, HALT), HALT);
  vector<int> pstart(n + 1, 0), pre(6 * n);   // pre[d] = list of (d0*6+b) with delta(d0,b)=d
  for (int i = 0; i < 6 * n; i++) pstart[delta[i] + 1]++;
  for (int d = 0; d < n; d++) pstart[d + 1] += pstart[d];
  { vector<int> fill(pstart.begin(), pstart.end()); for (int i = 0; i < 6 * n; i++) pre[fill[delta[i]]++] = i; }
  struct LT { int q, s, w, q2; }; vector<LT> left;
  for (int d = 0; d < n; d++)
    for (int q = 0; q < 2; q++)
      for (int s = 0; s < 6; s++) {
        int k = q * 6 + s;
        if (m.n[k] < 0) setb(row(s, 2 * d + q), HALT);
        else if (m.d[k] == 1) setb(row(s, 2 * d + q), 2 * delta[d * 6 + m.w[k]] + m.n[k]);
      }
  for (int q = 0; q < 2; q++) for (int s = 0; s < 6; s++) { int k = q * 6 + s; if (m.n[k] >= 0 && m.d[k] == -1) left.push_back({q, s, m.w[k], m.n[k]}); }
  setb(a.data(), HALT);
  auto closeA = [&]() {   // a = states from which HALT is reachable reading only blanks
    bool ch = true;
    while (ch) {
      ch = false;
      for (int i = 0; i < N; i++) {
        if (a[i >> 6] >> (i & 63) & 1) continue;
        const u64* r = row(0, i); for (int k = 0; k < W; k++) if (r[k] & a[k]) { setb(a.data(), i); ch = true; break; }
      }
    }
  };
  // semi-naive saturation: after the first pass only rows that changed in the previous pass are propagated
  static vector<u64> cur, nxt;               // cur/nxt[s*W..] = bitmask of NFA states whose row for symbol s changed
  cur.assign((size_t)6 * W, ~0ULL); nxt.assign((size_t)6 * W, 0);
  for (bool first = true;; first = false) {
    bool ch = false;
    for (const LT& t : left)
      for (int d = 0; d < n; d++) {
        int di = 2 * d + t.q; u64* dst = row(t.s, di);
        for (int pi = pstart[d]; pi < pstart[d + 1]; pi++) {
          int d0 = pre[pi] / 6, b = pre[pi] % 6, mi = 2 * d0 + t.q2;
          const u64* mask = row(b, mi);
          bool whole = first || ((cur[(size_t)b * W + (mi >> 6)] | nxt[(size_t)b * W + (mi >> 6)]) >> (mi & 63) & 1);
          bool any = false;
          for (int k = 0; k < W; k++) {
            u64 mk = mask[k]; if (!whole) mk &= cur[(size_t)t.w * W + k];
            while (mk) {
              if (!any) { std::fill(v.begin(), v.end(), 0); any = true; }
              int j = k * 64 + __builtin_ctzll(mk); mk &= mk - 1; const u64* r = row(t.w, j); for (int z = 0; z < W; z++) v[z] |= r[z];
            }
          }
          if (!any) continue;
          u64 diff = 0; for (int z = 0; z < W; z++) { diff |= v[z] & ~dst[z]; dst[z] |= v[z]; }
          if (diff) { nxt[(size_t)t.s * W + (di >> 6)] |= 1ULL << (di & 63); ch = true; }
        }
      }
    if (!ch) break;
    closeA();
    if (a[0] & 1) return false;   // monotone: start state (d=0, A) already accepting
    cur.swap(nxt); std::fill(nxt.begin(), nxt.end(), 0);
  }
  closeA();
  if (a[0] & 1) return false;
  return true;
}

struct Lv { int first, second, mode, per, cap; };
static vector<Lv> parseLv(const string& s) { vector<Lv> v; stringstream ss(s); string t; while (getline(ss, t, ',')) { int w, h, md = 0, pr = 1, cp = 0; if (sscanf(t.c_str(), "%d:%d:%d:%d:%d", &w, &h, &md, &pr, &cp) >= 2) v.push_back({w, h, md, max(1, pr), cp}); } return v; }
struct Stage { u64 steps; int nmax; vector<Lv> lv; int maxw; };
static const char* DEF_L1 = "16:6,28:12,22:9,36:14,16:2:1:1:20000,24:4:1:1:30000,40:2:1:1:30000,60:3:1:1:60000,32:8:1:1:30000,80:4:1:1:60000";
static bool parseStage(const string& s, Stage& st) {   // "steps|nmax|levels"
  if (s.empty()) return false;
  size_t a = s.find('|'); if (a == string::npos) return false; size_t b = s.find('|', a + 1); if (b == string::npos) return false;
  st.steps = (u64)atof(s.substr(0, a).c_str()); st.nmax = atoi(s.substr(a + 1, b - a - 1).c_str()); st.lv = parseLv(s.substr(b + 1));
  st.maxw = 0; for (auto& l : st.lv) st.maxw = max(st.maxw, l.first); return !st.lv.empty();
}
int main(int argc, char** argv) {
  Args A; A.parse(argc, argv, 1);
  // stages 1 and 2 default to exactly the L1 sweep (steps 100000 / 1500000, nmax 200); stage3.. are additions (empty value = off)
  vector<Stage> stages;
  for (int i = 1; i <= 8; i++) {
    string key = "stage" + to_string(i), def;
    if (i == 1) def = string("1e5|200|") + DEF_L1; else if (i == 2) def = "1.5e6|200|22:9,28:12,36:14";
    Stage st; if (parseStage(A.s(key, def), st)) stages.push_back(st);
  }
  u64 maxbytes = A.u("cfgbytes", 300000000ULL); int samplew = A.i("samplew", 0); for (auto& sg : stages) sg.maxw = max(sg.maxw, samplew); double budget = A.dbl("budget_ms", 0);
  vector<string> fills; { string s = A.s("fill", "sink"); stringstream ss(s); string t; while (getline(ss, t, ',')) fills.push_back(t); }
  signal(SIGINT, onsig); signal(SIGTERM, onsig);
  vector<string> lines; { ifstream f(A.s("list")); string l; while (getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty()) lines.push_back(l); } }
  vector<u32> ids;
  if (A.s("ids") != "") { ifstream f(A.s("ids")); u64 x; while (f >> x) ids.push_back(x); } else for (u32 i = 0; i < lines.size(); i++) ids.push_back(i);
  int part = A.i("part", 0), nparts = A.i("nparts", 1);
  string out = A.s("out"); unordered_set<u32> done;
  { ifstream f(out); string l; while (getline(f, l)) { if (l.empty() || l.back() != '$') continue; done.insert((u32)atoll(l.c_str())); } }
  if (A.s("skip") != "") { ifstream f(A.s("skip")); string l; while (getline(f, l)) { if (!l.empty() && isdigit((unsigned char)l[0])) done.insert((u32)atoll(l.c_str())); } }   // ids to skip (first column)
  FILE* fo = fopen(out.c_str(), "a"); if (!fo) { perror("out"); return 1; }
  Sample S; vector<Node> T; vector<int> delta, d2;
  u64 nrun = 0, nn = 0; double tot = 0;
  map<string, array<double, 3>> LS;   // "stage:lvl" -> calls, ms, wins
  for (size_t kk = 0; kk < ids.size() && !g_stop; kk++) {
    if ((int)(kk % nparts) != part || done.count(ids[kk])) continue;
    u32 id = ids[kk]; TM m; if (!parseTM(lines[id], m)) { fprintf(stderr, "bad line %u\n", id); continue; }
    double t0 = cpuMs(); char st = 'U'; string info = "reason=nodfa"; u64 firstSteps = 0;
    TM mm = m; for (int i = 0; i < 12; i++) mm.d[i] = -m.d[i];
    int bign = 0, tried = 0, prevReason = -1, prevMaxw = 0; u64 prevSteps = 0, laststage = 0;
    for (size_t si = 0; si < stages.size() && st == 'U'; si++) {
      const Stage& sg = stages[si];
      if (si > 0) {
        bool ok = (prevReason == R_STEP && sg.steps > prevSteps) || (prevReason == R_WIDTH && sg.maxw > prevMaxw);
        if (!ok) continue;
      }
      sample(m, sg.maxw, sg.steps, maxbytes, S);
      if (si == 0) firstSteps = S.steps;
      prevReason = S.reason; prevMaxw = sg.maxw; prevSteps = sg.steps; laststage = si + 1;
      if (S.halted) { st = 'H'; info = "type=sample"; break; }
      if (S.reason == R_BYTES) continue;
      set<pair<int, u64>> triedh;
      for (auto& lv : sg.lv) {
        if (budget > 0 && cpuMs() - t0 > budget) break;
        for (int mir = 0; mir < 2 && st == 'U'; mir++) {
          double l0 = cpuMs(); int n = 0;
          string lk = to_string(si + 1) + ":" + to_string(lv.first) + ":" + to_string(lv.second) + ":" + to_string(lv.mode) + ":" + to_string(lv.per) + ":" + to_string(lv.cap) + "@" + to_string(sg.nmax);
          bool okl = learn(S, mir, lv.first, lv.second, lv.mode, lv.per, lv.cap, sg.nmax, T, delta, n);
          if (!okl) { bign++; auto& e = LS[lk]; e[0]++; e[1] += cpuMs() - l0; continue; }
          u64 dh = n; for (int x : delta) dh = mix(dh * 31 + x + 2);
          if (!triedh.insert({mir, dh}).second) { auto& e = LS[lk]; e[0]++; e[1] += cpuMs() - l0; continue; }   // same DFA already refuted
          bool undef = false; for (int x : delta) if (x < 0) { undef = true; break; }
          for (auto& f : fills) {
            d2 = delta; int nn2 = n;
            if (undef) {
              if (f == "sink") { for (auto& x : d2) if (x < 0) x = n; for (int c = 0; c < 6; c++) d2.push_back(n); nn2 = n + 1; }
              else if (f == "self") { for (int i = 0; i < n * 6; i++) if (d2[i] < 0) d2[i] = i / 6; }
              else { for (auto& x : d2) if (x < 0) x = 0; }
            }
            tried++;
            if (verify(mir ? mm : m, d2.data(), nn2)) {
              st = 'N';
              info = "type=lfar stage=" + to_string(si + 1) + " lvl=" + to_string(lv.first) + ":" + to_string(lv.second) + ":" + to_string(lv.mode) + ":" + to_string(lv.per) + ":" + to_string(lv.cap) + " mirror=" + to_string(mir) + " fill=" + f + " n=" + to_string(nn2) + " dfa=";
              for (int i = 0; i < nn2 * 6; i++) { if (i) info += (i % 6 ? "." : "|"); info += to_string(d2[i]); }
              break;
            }
            if (!undef) break;
          }
          auto& e = LS[lk]; e[0]++; e[1] += cpuMs() - l0; if (st == 'N') e[2]++;
        }
        if (st != 'U') break;
      }
      if (st == 'U') info = "reason=nodfa tried=" + to_string(tried) + " bign=" + to_string(bign) + " stages=" + to_string(laststage) + " cfgs=" + to_string(S.c.size());
    }
    double dt = cpuMs() - t0; tot += dt; nrun++; nn += st == 'N';
    fprintf(fo, "%u\t%c\t%llu\t%.2f\t%s\t$\n", id, st, (unsigned long long)firstSteps, dt, info.c_str()); fflush(fo);
  }
  fclose(fo);
  fprintf(stderr, "[lfar part %d/%d] ran=%llu N=%llu cpu=%.1fs%s\n", part, nparts, (unsigned long long)nrun, (unsigned long long)nn, tot / 1e3, g_stop ? " (interrupted; restartable)" : "");
  if (A.s("stats") != "") { FILE* fs = fopen(A.s("stats").c_str(), "a"); for (auto& kv : LS) fprintf(fs, "%s\t%.0f\t%.1f\t%.0f\n", kv.first.c_str(), kv.second[0], kv.second[1], kv.second[2]); fclose(fs); }
  return 0;
}
