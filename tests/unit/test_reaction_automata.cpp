// MG-239 acceptance: five strategies on bounded integer grids (Gray-Scott-inspired ring, Greenberg-Hastings excitable
// ring, Fredkin second-order reversible elementary automaton, cyclic automaton, pulse-coupled integer oscillators).
// Each update rule is checked against reference steps computed by hand from its definition (values in the comments)
// and against an independent re-implementation written here. Each strategy's notes must expose the model state
// exactly, over seeds and metres, and the property must fail for the other strategies and for existing automata and
// layered-rhythm strategies. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/reaction_automata.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ra = mg::gen::ra;
using Row = std::vector<int>;

namespace {

const std::vector<std::string> kIds = {"ra_gray_scott_rhythm", "ra_excitable_ring", "ra_reversible_palindrome",
                                       "ra_cyclic_waves", "ra_coupled_cells"};
const std::vector<std::string> kExisting = {"ca_rule30_rhythm", "ca_rule90_texture", "ca_rule110_melody",
                                            "ca_rule184_pulse", "life_texture", "polyrhythm_layers"};
const int kS = 4096;

// ---- independent re-implementations ----
long long floorDiv(long long a, long long b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
std::pair<Row, Row> refGs(const Row& u, const Row& v) {
    int L = static_cast<int>(u.size());
    Row nu(u.size()), nv(v.size());
    for (int i = 0; i < L; ++i) {
        auto at = [&](const Row& x, int j) { return static_cast<long long>(x[static_cast<std::size_t>((j % L + L) % L)]); };
        long long ui = at(u, i), vi = at(v, i);
        long long lu = at(u, i - 1) + at(u, i + 1) - 2 * ui, lv = at(v, i - 1) + at(v, i + 1) - 2 * vi;
        long long r = ui * vi * vi / (static_cast<long long>(kS) * kS);
        long long a = ui + floorDiv(lu, 5) - r + floorDiv(3 * (kS - ui), 100);
        long long b = vi + floorDiv(lv, 10) + r - floorDiv(9 * vi, 100);
        nu[static_cast<std::size_t>(i)] = static_cast<int>(std::clamp<long long>(a, 0, kS));
        nv[static_cast<std::size_t>(i)] = static_cast<int>(std::clamp<long long>(b, 0, kS));
    }
    return {nu, nv};
}
std::vector<Row> refGsBars(int L, int c0, int bars) {
    Row u(static_cast<std::size_t>(L), kS), v(static_cast<std::size_t>(L), 0);
    auto seed = [&](int c) { for (int d : {0, 1}) { u[static_cast<std::size_t>((c + d) % L)] = kS / 2; v[static_cast<std::size_t>((c + d) % L)] = kS / 4; } };
    seed(c0);
    std::vector<Row> rows;
    for (int b = 0; b < bars; ++b) {
        for (int k = 0; k < 20; ++k) std::tie(u, v) = refGs(u, v);
        rows.push_back(v);
        if (*std::max_element(v.begin(), v.end()) < 256) seed(c0 + 3 * (b + 1));
    }
    return rows;
}
Row refGh(const Row& s) {  // Greenberg-Hastings, states 0..4
    int L = static_cast<int>(s.size());
    Row n(s.size());
    for (int i = 0; i < L; ++i) {
        int x = s[static_cast<std::size_t>(i)];
        bool exc = s[static_cast<std::size_t>((i + L - 1) % L)] == 1 || s[static_cast<std::size_t>((i + 1) % L)] == 1;
        n[static_cast<std::size_t>(i)] = x == 0 ? (exc ? 1 : 0) : (x + 1) % 5;
    }
    return n;
}
Row refEca(const Row& x, int rule) {
    int L = static_cast<int>(x.size());
    Row n(x.size());
    for (int i = 0; i < L; ++i) {
        int idx = 4 * x[static_cast<std::size_t>((i + L - 1) % L)] + 2 * x[static_cast<std::size_t>(i)] + x[static_cast<std::size_t>((i + 1) % L)];
        n[static_cast<std::size_t>(i)] = (rule >> idx) & 1;
    }
    return n;
}
Row xorRow(Row a, const Row& b) { for (std::size_t i = 0; i < a.size(); ++i) a[i] ^= b[i]; return a; }
Row refCyclic(const Row& s, int n) {
    int L = static_cast<int>(s.size());
    Row r(s.size());
    for (int i = 0; i < L; ++i) {
        int x = s[static_cast<std::size_t>(i)], nx = (x + 1) % n;
        bool adv = s[static_cast<std::size_t>((i + L - 1) % L)] == nx || s[static_cast<std::size_t>((i + 1) % L)] == nx;
        r[static_cast<std::size_t>(i)] = adv ? nx : x;
    }
    return r;
}
// One step of the pulse-coupled oscillators; returns the voices that fired (ascending).
Row refCoupledStep(Row& ph, int T, int e) {
    for (int& p : ph) ++p;
    std::vector<bool> fired(ph.size(), false);
    Row out;
    for (bool any = true; any;) {
        any = false;
        Row now;
        for (std::size_t j = 0; j < ph.size(); ++j) if (!fired[j] && ph[j] >= T) now.push_back(static_cast<int>(j));
        for (int j : now) { fired[static_cast<std::size_t>(j)] = true; ph[static_cast<std::size_t>(j)] = 0; out.push_back(j); any = true; }
        for (std::size_t j = 0; j < ph.size(); ++j) if (!fired[j]) ph[j] += e * static_cast<int>(now.size());
    }
    std::sort(out.begin(), out.end());
    return out;
}

// ---- musical helpers ----
Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int perBar(const StrategyInput& in) { return static_cast<int>((barStart(in, 1) - barStart(in, 0)) / halfBeat(in)); }
int totalSteps(const StrategyInput& in) { return perBar(in) * in.bars; }
std::vector<int> scaleIn(const StrategyInput& in, int lo, int hi) {
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
std::vector<int> tonesIn(const StrategyInput& in, Tick t) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (chordTone(in, t, p)) v.push_back(p);
    return v;
}
std::vector<std::vector<int>> thirds(const StrategyInput& in) {
    int span1 = in.high - in.low + 1, b1 = in.low + span1 / 3, b2 = in.low + 2 * span1 / 3;
    return {scaleIn(in, in.low, b1 - 1), scaleIn(in, b1, b2 - 1), scaleIn(in, b2, in.high)};
}
using Key = std::tuple<Tick, Tick, int>;
std::vector<Key> keys(const std::vector<Note>& v) {
    std::vector<Key> k;
    for (const auto& n : v) k.emplace_back(n.start, n.duration, n.pitch);
    std::sort(k.begin(), k.end());
    return k;
}
bool same(std::vector<Key> e, const std::vector<Note>& v) { std::sort(e.begin(), e.end()); return e == keys(v); }
// Notes per step index (only notes on the grid with duration h), else empty map and ok = false.
std::map<int, std::set<int>> byStep(const StrategyInput& in, const std::vector<Note>& v, bool& ok) {
    std::map<int, std::set<int>> m;
    ok = true;
    Tick h = halfBeat(in);
    for (const auto& n : v) {
        if (n.duration != h || (n.start - barStart(in, 0)) % h != 0) { ok = false; return {}; }
        m[static_cast<int>((n.start - barStart(in, 0)) / h)].insert(n.pitch);
    }
    return m;
}

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), h = halfBeat(in);
    std::set<std::pair<Tick, int>> seen;
    std::map<Tick, int> perOnset;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if ((n.start - t0) % h != 0) return "off the half-beat grid";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate pitch at an onset";
        if (++perOnset[n.start] > 4) return "more than four notes at an onset";
    }
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["ra_gray_scott_rhythm"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int N = perBar(in);
        Tick h = halfBeat(in);
        for (int c0 = 0; c0 < N; ++c0) {
            auto rows = refGsBars(N, c0, in.bars);
            std::vector<Key> e;
            for (int b = 0; b < in.bars; ++b)
                for (int c = 0; c < N; ++c) {
                    int x = rows[static_cast<std::size_t>(b)][static_cast<std::size_t>(c)];
                    if (x < 512) continue;
                    Tick t = barStart(in, b) + c * h;
                    auto ct = tonesIn(in, t);
                    e.emplace_back(t, h, ct[static_cast<std::size_t>((x - 512) * static_cast<int>(ct.size()) / 3585)]);
                }
            if (same(e, v)) return true;
        }
        return false;
    };
    m["ra_excitable_ring"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        bool ok = false;
        auto act = byStep(in, v, ok);
        if (!ok) return false;
        auto sp = scaleIn(in, in.low, in.high);
        int P = static_cast<int>(sp.size()), S = totalSteps(in);
        for (int c0 = 0; c0 < P; ++c0)
            for (int d = 0; d < 3; ++d) {
                int Tp = (P + 1) / 2 + d;
                Row s(static_cast<std::size_t>(P), 0);
                bool match = true;
                std::size_t count = 0;
                for (int k = 0; match && k < S; ++k) {
                    if (k % Tp == 0 && s[static_cast<std::size_t>(c0)] == 0) s[static_cast<std::size_t>(c0)] = 1;
                    std::set<int> want;
                    for (int c = 0; c < P; ++c) if (s[static_cast<std::size_t>(c)] == 1) want.insert(sp[static_cast<std::size_t>(c)]);
                    auto it = act.find(k);
                    match = want == (it == act.end() ? std::set<int>{} : it->second);
                    count += want.empty() ? 0 : 1;
                    s = refGh(s);
                }
                if (match && count == act.size()) return true;
            }
        return false;
    };
    m["ra_reversible_palindrome"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int N = perBar(in), B = in.bars;
        Tick h = halfBeat(in);
        std::vector<Row> rows(static_cast<std::size_t>(B), Row(static_cast<std::size_t>(N), 0));
        for (const auto& n : v) {
            int b = barOf(in, n.start) - in.startBar;
            Tick off = n.start - barStart(in, b);
            if (n.duration != h || off % h != 0) return false;
            int c = static_cast<int>(off / h);
            auto ct = tonesIn(in, n.start);
            if (n.pitch != ct[static_cast<std::size_t>(c) % ct.size()]) return false;
            rows[static_cast<std::size_t>(b)][static_cast<std::size_t>(c)] = 1;
        }
        if (std::count(rows[0].begin(), rows[0].end(), 1) == 0) return false;
        for (int b = 0; b < B; ++b) if (rows[static_cast<std::size_t>(b)] != rows[static_cast<std::size_t>(B - 1 - b)]) return false;
        int H = (B + 1) / 2;
        for (int rule : {30, 90, 110, 150}) {
            bool okRule = true;
            Row prev(static_cast<std::size_t>(N), 0);
            for (int g = 1; okRule && g < H; ++g) {
                okRule = rows[static_cast<std::size_t>(g)] == xorRow(refEca(rows[static_cast<std::size_t>(g - 1)], rule), prev);
                prev = rows[static_cast<std::size_t>(g - 1)];
            }
            if (okRule && H >= 3) return true;  // at least two recurrence checks (B >= 5)
        }
        return false;
    };
    m["ra_cyclic_waves"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int N = perBar(in);
        Tick h = halfBeat(in);
        auto sp = scaleIn(in, in.low, in.high);
        int P = static_cast<int>(sp.size());
        std::map<std::pair<int, int>, int> at;  // (bar, cell) -> pitch
        for (const auto& n : v) {
            int b = barOf(in, n.start) - in.startBar;
            Tick off = n.start - barStart(in, b);
            if (n.duration != h || off % h != 0 || at.count({b, static_cast<int>(off / h)})) return false;
            at[{b, static_cast<int>(off / h)}] = n.pitch;
        }
        for (int n = 3; n <= 5; ++n) {
            auto pitchOf = [&](int s) { return sp[static_cast<std::size_t>(s * (P - 1) / (n - 1))]; };
            Row s(static_cast<std::size_t>(N));
            bool ok = true;
            for (int c = 0; ok && c < N; ++c) {
                auto it = at.find({0, c});
                ok = it != at.end();
                int found = -1;
                for (int x = 0; ok && x < n; ++x) if (pitchOf(x) == it->second) found = x;
                ok = ok && found >= 0;
                if (ok) s[static_cast<std::size_t>(c)] = found;
            }
            std::size_t count = static_cast<std::size_t>(N);
            for (int b = 1; ok && b < in.bars; ++b) {
                Row nx = refCyclic(s, n);
                for (int c = 0; ok && c < N; ++c) {
                    auto it = at.find({b, c});
                    bool changed = nx[static_cast<std::size_t>(c)] != s[static_cast<std::size_t>(c)];
                    ok = changed ? (it != at.end() && it->second == pitchOf(nx[static_cast<std::size_t>(c)])) : it == at.end();
                    count += changed ? 1 : 0;
                }
                s = nx;
            }
            if (ok && count == at.size()) return true;
        }
        return false;
    };
    m["ra_coupled_cells"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        bool ok = false;
        auto act = byStep(in, v, ok);
        if (!ok) return false;
        int N = perBar(in), S = totalSteps(in);
        auto zones = thirds(in);
        for (int e = 1; e <= 2; ++e)
            for (int a = 0; a < N; ++a)
                for (int b = 0; b < N; ++b)
                    for (int c = 0; c < N; ++c) {
                        Row ph = {a, b, c}, cnt = {0, 0, 0};
                        bool match = true;
                        std::size_t steps = 0;
                        for (int k = 0; match && k < S; ++k) {
                            std::set<int> want;
                            for (int j : refCoupledStep(ph, N, e)) {
                                const auto& z = zones[static_cast<std::size_t>(j)];
                                want.insert(z[static_cast<std::size_t>(cnt[static_cast<std::size_t>(j)]++) % z.size()]);
                            }
                            auto it = act.find(k);
                            match = want == (it == act.end() ? std::set<int>{} : it->second);
                            steps += want.empty() ? 0 : 1;
                        }
                        if (match && steps == act.size()) return true;
                    }
        return false;
    };
    return m;
}

StrategyInput mkInput(Context c, int low = 60, int high = 91, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"narrow_60_72", mkInput(catalogFixtureContext(), 60, 72)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}
Row cells(int L, std::initializer_list<int> live) { Row r(static_cast<std::size_t>(L), 0); for (int c : live) r[static_cast<std::size_t>(c)] = 1; return r; }

}  // namespace

class TestReactionAutomata : public QObject {
    Q_OBJECT
private slots:
    void grayScottReferenceSteps();
    void excitableReferenceSteps();
    void reversibleReferenceSteps();
    void cyclicReferenceSteps();
    void coupledReferenceSteps();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestReactionAutomata::grayScottReferenceSteps() {
    // By hand, middle cell: lap u = 4096, /5 -> 819; r = 2048 * 1024^2 / 4096^2 = 128; feed 3 * 2048 / 100 -> 61;
    // u' = 2048 + 819 - 128 + 61 = 2800; lap v = -2048, /10 -> -205 (floor); kill 9 * 1024 / 100 -> 92;
    // v' = 1024 - 205 + 128 - 92 = 855. Outer cells: lap u = -2048 -> -410: u' = 3686; lap v = 1024 -> 102: v' = 102.
    auto s = ra::grayScottUpdate({{4096, 2048, 4096}, {0, 1024, 0}});
    QCOMPARE(s.u, (Row{3686, 2800, 3686}));
    QCOMPARE(s.v, (Row{102, 855, 102}));
    // edge case: the first bar always sounds (some cell reaches the 512 threshold) for ring sizes 4..16
    for (int L = 4; L <= 16; ++L)
        for (int c0 = 0; c0 < L; ++c0) {
            auto first = ra::grayScottBars(L, c0, 1).front();
            QVERIFY2(*std::max_element(first.begin(), first.end()) >= 512, ("silent first bar, cells " + std::to_string(L)).c_str());
        }
    // independent implementation and real-arithmetic model
    for (int L : {6, 8, 12})
        for (int c0 = 0; c0 < L; ++c0) {
            QCOMPARE(ra::grayScottBars(L, c0, 16), refGsBars(L, c0, 16));
            Row u(static_cast<std::size_t>(L), kS), v(static_cast<std::size_t>(L), 0);
            std::vector<double> uf(static_cast<std::size_t>(L), 1.0), vf(static_cast<std::size_t>(L), 0.0);
            for (int d : {0, 1}) {
                auto c = static_cast<std::size_t>((c0 + d) % L);
                u[c] = kS / 2; v[c] = kS / 4; uf[c] = 0.5; vf[c] = 0.25;
            }
            for (int k = 0; k < 20; ++k) {
                auto n = ra::grayScottUpdate({u, v});
                u = n.u; v = n.v;
                std::vector<double> nu(uf), nv(vf);
                for (int i = 0; i < L; ++i) {
                    auto at = [&](const std::vector<double>& x, int j) { return x[static_cast<std::size_t>((j + L) % L)]; };
                    double ui = at(uf, i), vi = at(vf, i), r = ui * vi * vi;
                    nu[static_cast<std::size_t>(i)] = std::clamp(ui + (at(uf, i - 1) + at(uf, i + 1) - 2 * ui) / 5 - r + 0.03 * (1 - ui), 0.0, 1.0);
                    nv[static_cast<std::size_t>(i)] = std::clamp(vi + (at(vf, i - 1) + at(vf, i + 1) - 2 * vi) / 10 + r - 0.09 * vi, 0.0, 1.0);
                }
                uf = nu; vf = nv;
                for (int i = 0; i < L; ++i)
                    QVERIFY2(std::abs(u[static_cast<std::size_t>(i)] / double(kS) - uf[static_cast<std::size_t>(i)]) <= 0.02 &&
                             std::abs(v[static_cast<std::size_t>(i)] / double(kS) - vf[static_cast<std::size_t>(i)]) <= 0.02, "fixed point vs real arithmetic");
            }
        }
}

void TestReactionAutomata::excitableReferenceSteps() {
    // 9-cell ring, pacemaker 4, no second excitation: fronts at distance t until they meet at cells 0 and 8.
    auto run = ra::excitableRun(9, 4, 100, 10);
    const std::vector<std::set<int>> want = {{4}, {3, 5}, {2, 6}, {1, 7}, {0, 8}, {}, {}, {}, {}, {}};
    QCOMPARE(static_cast<int>(run.size()), 10);
    for (int t = 0; t < 10; ++t) {
        std::set<int> got;
        for (int c = 0; c < 9; ++c) if (run[static_cast<std::size_t>(t)][static_cast<std::size_t>(c)] == 1) got.insert(c);
        QCOMPARE(got, want[static_cast<std::size_t>(t)]);
    }
    QCOMPARE(run[9], Row(9, 0));  // back to rest
    // closed form of the first wave and the independent rule on other rings
    for (int P : {7, 8, 10, 16}) {
        auto r = ra::excitableRun(P, 0, 1000, 3 * P);
        Row s(static_cast<std::size_t>(P), 0);
        s[0] = 1;
        for (int t = 0; t < 3 * P; ++t) {
            QCOMPARE(r[static_cast<std::size_t>(t)], s);
            if (t <= P / 2)
                for (int c = 0; c < P; ++c) {
                    int d = std::min(c, P - c);
                    QCOMPARE(s[static_cast<std::size_t>(c)] == 1, d == t);
                }
            s = refGh(s);
        }
    }
    Row x = {0, 1, 2, 3, 4, 0, 1, 0};
    QCOMPARE(ra::excitableUpdate(x), refGh(x));
}

void TestReactionAutomata::reversibleReferenceSteps() {
    // rule 90 (left XOR right), 8 cells, x(-1) = 0, x(0) = {3}: x(1) = {2, 4}; x(2) = f(x(1)) XOR x(0) = {1, 5} XOR {3}.
    Row z(8, 0), x0 = cells(8, {3});
    Row x1 = ra::reversibleNext(z, x0, 90);
    QCOMPARE(x1, cells(8, {2, 4}));
    QCOMPARE(ra::reversibleNext(x0, x1, 90), cells(8, {1, 3, 5}));
    QCOMPARE(ra::ecaUpdate(x0, 30), cells(8, {2, 3, 4}));  // rule 30 from one cell: 001, 010, 100 -> 1
    QCOMPARE(ra::ecaUpdate(x0, 150), cells(8, {2, 3, 4}));
    QCOMPARE(ra::ecaUpdate(x0, 110), cells(8, {2, 3}));     // 110: 001 -> 1, 010 -> 1, 100 -> 0
    // exact reversibility over 40 generations for every listed rule (independent first-order rule)
    for (int rule : {30, 90, 110, 150})
        for (int seed = 1; seed < 12; ++seed) {
            Row prev(12, 0), cur(12, 0);
            for (int c = 0; c < 12; ++c) cur[static_cast<std::size_t>(c)] = ((seed * 37 + c * c * 11) >> 2) & 1;
            cur[0] = 1;
            std::vector<Row> gens = {prev, cur};
            for (int t = 0; t < 40; ++t) {
                Row nx = ra::reversibleNext(gens[gens.size() - 2], gens.back(), rule);
                QCOMPARE(nx, xorRow(refEca(gens.back(), rule), gens[gens.size() - 2]));
                gens.push_back(nx);
            }
            Row later = gens.back(), now = gens[gens.size() - 2];
            for (int t = static_cast<int>(gens.size()) - 3; t >= 0; --t) {  // backward: x(t) = f(x(t+1)) XOR x(t+2)
                Row earlier = ra::reversibleNext(later, now, rule);
                QCOMPARE(earlier, gens[static_cast<std::size_t>(t)]);
                later = now;
                now = earlier;
            }
        }
}

void TestReactionAutomata::cyclicReferenceSteps() {
    // n = 3: cell 0 (0, neighbour 1 holds 1) -> 1; cell 1 (1, neighbour 2 holds 2) -> 2; cell 2 (2, neighbour 3 holds 0)
    // -> 0; cell 3 (0, neighbours 2, 0) stays; cell 4 (0, neighbours 0, 2) stays; cell 5 (2, neighbours 0, 0) -> 0.
    QCOMPARE(ra::cyclicUpdate({0, 1, 2, 0, 0, 2}, 3), (Row{1, 2, 0, 0, 0, 0}));
    for (int n = 3; n <= 5; ++n)
        for (int seed = 0; seed < 20; ++seed) {
            Row s(12);
            for (int c = 0; c < 12; ++c) s[static_cast<std::size_t>(c)] = (seed * 7 + c * 5 + c * c) % n;
            for (int t = 0; t < 30; ++t) {
                Row nx = ra::cyclicUpdate(s, n);
                QCOMPARE(nx, refCyclic(s, n));
                for (std::size_t c = 0; c < s.size(); ++c) QVERIFY(nx[c] == s[c] || nx[c] == (s[c] + 1) % n);
                s = nx;
            }
        }
}

void TestReactionAutomata::coupledReferenceSteps() {
    // Period 4, coupling 1, phases (0, 1, 3). Step 0: (1, 2, 4): voice 2 fires, others + 1 -> (2, 3, 0).
    // Step 1: (3, 4, 1): voice 1 fires -> voice 0 reaches 4 and fires in the same step (absorption); voice 2 gets
    // + 1 + 1 -> (0, 0, 3). Step 2: (1, 1, 4): voice 2 fires -> (2, 2, 0). Step 3: (3, 3, 1): none.
    // Step 4: (4, 4, 2): voices 0, 1 fire, voice 2 gets + 2 -> fires: all synchronised, then every 4 steps.
    auto f = ra::coupledRun({0, 1, 3}, 4, 1, 9);
    QCOMPARE(f, (std::vector<Row>{{2}, {0, 1}, {2}, {}, {0, 1, 2}, {}, {}, {}, {0, 1, 2}}));
    for (int e = 1; e <= 2; ++e)
        for (int seed = 0; seed < 30; ++seed) {
            Row ph = {seed % 8, (seed * 3) % 8, (seed * 5 + 1) % 8};
            auto got = ra::coupledRun(ph, 8, e, 64);
            for (int k = 0; k < 64; ++k) QCOMPARE(got[static_cast<std::size_t>(k)], refCoupledStep(ph, 8, e));
        }
}

void TestReactionAutomata::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("automata"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestReactionAutomata::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestReactionAutomata::propertiesHoldAcrossSeedsAndContexts() {
    auto props = properties();
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                QVERIFY2(props.at(id)(ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestReactionAutomata::propertyMatrixSeparatesStrategies() {
    auto props = properties();
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += props.at(id)(ni.in, run(o, ni.in, seed)) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestReactionAutomata::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("automata.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("automata.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("automata.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = ra::automataStrategy("ra_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "automata.unknown_strategy");
}

void TestReactionAutomata::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ra::automataStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestReactionAutomata::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_reaction_automata, TestReactionAutomata)
#include "test_reaction_automata.moc"
