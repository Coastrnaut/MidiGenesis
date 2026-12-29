// MG-240 acceptance: graph-based composition. The graph library is checked against oracles written here (brute-force
// path enumeration, an independent Kruskal minimum spanning tree, edge multiset checks) and hand-made graphs,
// including disconnected and odd-degree graphs that must fail with typed errors (Königsberg). Each strategy's notes
// must expose its graph structure exactly over seeds and metres, and the property must fail for the other strategies
// and for existing walk, Markov, motif and progression strategies. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/graph_composition.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace gc = mg::gen::gc;
using Row = std::vector<int>;

namespace {

const std::vector<std::string> kIds = {"gc_degree_walk", "gc_chord_graph", "gc_path_motif", "gc_eulerian_phrase", "gc_spanning_tree_form"};
const std::vector<std::string> kExisting = {"random_walk_melody", "markov_order1", "motif_sequence_up", "motif_repetition",
                                            "hp_circle_of_fifths", "hp_descending_thirds"};

// ---- oracles ----
// All simple paths s..t by depth-first enumeration (small graphs only): minimum total weight.
long long bruteShortest(const gc::Graph& g, int s, int t) {
    long long best = -1;
    std::vector<bool> seen(static_cast<std::size_t>(g.n), false);
    std::function<void(int, long long)> dfs = [&](int u, long long w) {
        if (u == t) { if (best < 0 || w < best) best = w; return; }
        seen[static_cast<std::size_t>(u)] = true;
        for (const auto& e : g.edges) {
            int v = e.u == u ? e.v : (!g.directed && e.v == u ? e.u : -1);
            if (v >= 0 && !seen[static_cast<std::size_t>(v)]) dfs(v, w + e.w);
        }
        seen[static_cast<std::size_t>(u)] = false;
    };
    dfs(s, 0);
    return best;
}
long long kruskalWeight(const gc::Graph& g, bool& connected) {
    std::vector<gc::Edge> es = g.edges;
    std::stable_sort(es.begin(), es.end(), [](const gc::Edge& a, const gc::Edge& b) { return a.w < b.w; });
    Row parent(static_cast<std::size_t>(g.n));
    for (int i = 0; i < g.n; ++i) parent[static_cast<std::size_t>(i)] = i;
    std::function<int(int)> find = [&](int x) { return parent[static_cast<std::size_t>(x)] == x ? x : parent[static_cast<std::size_t>(x)] = find(parent[static_cast<std::size_t>(x)]); };
    long long w = 0;
    int joined = 0;
    for (const auto& e : es) {
        int a = find(e.u), b = find(e.v);
        if (a != b) { parent[static_cast<std::size_t>(a)] = b; w += e.w; ++joined; }
    }
    connected = joined == g.n - 1;
    return w;
}
bool usesEachEdgeOnce(const gc::Graph& g, const Row& c) {
    if (c.size() != g.edges.size() + 1 || c.front() != c.back()) return false;
    std::multiset<std::pair<int, int>> want, got;
    for (const auto& e : g.edges) want.insert({std::min(e.u, e.v), std::max(e.u, e.v)});
    for (std::size_t i = 0; i + 1 < c.size(); ++i) got.insert({std::min(c[i], c[i + 1]), std::max(c[i], c[i + 1])});
    return want == got;
}
int hops(int a, int b) { int d = std::abs(a - b); return (d + 1) / 2; }  // scale-step graph (steps of 1 or 2)

// ---- musical helpers ----
Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int perBar(const StrategyInput& in) { return static_cast<int>((barStart(in, 1) - barStart(in, 0)) / halfBeat(in)); }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const Row& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
int degreeOf(const StrategyInput& in, int p) {  // scale degree 0..6 from the key's interval list
    auto s = in.ctx.scale();
    int rel = theory::pc(p - in.ctx.key.tonic);
    for (std::size_t i = 0; i < s.intervals.size(); ++i) if (s.intervals[i] == rel) return static_cast<int>(i);
    return -1;
}
// Monophonic line on the half-beat grid with one note per step: scale ranks, or empty.
Row monoRanks(const StrategyInput& in, const std::vector<Note>& v) {
    auto sp = scaleIn(in);
    Tick h = halfBeat(in);
    int S = perBar(in) * in.bars;
    if (static_cast<int>(v.size()) != S) return {};
    Row r;
    for (int k = 0; k < S; ++k) {
        const Note& n = v[static_cast<std::size_t>(k)];
        if (n.start != barStart(in, 0) + k * h || n.duration != h) return {};
        int x = rankOf(sp, n.pitch);
        if (x < 0) return {};
        r.push_back(x);
    }
    return r;
}
// Notes of bar b in order (monophonic, each starting where the previous ends, the last ending at the bar end).
bool barLine(const StrategyInput& in, const std::vector<Note>& v, int b, Row& ranks) {
    auto sp = scaleIn(in);
    Tick h = halfBeat(in), s = barStart(in, b), e = barStart(in, b + 1);
    std::vector<Note> ns;
    for (const auto& n : v) if (n.start >= s && n.start < e) ns.push_back(n);
    ranks.clear();
    for (std::size_t i = 0; i < ns.size(); ++i) {
        if (ns[i].start != s + static_cast<Tick>(i) * h) return false;
        if (ns[i].duration != (i + 1 == ns.size() ? e - ns[i].start : h)) return false;
        int x = rankOf(sp, ns[i].pitch);
        if (x < 0) return false;
        ranks.push_back(x);
    }
    return !ranks.empty();
}

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), h = halfBeat(in);
    std::set<std::pair<Tick, int>> seen;
    std::map<Tick, int> perOnset;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if ((n.start - t0) % h != 0) return "off the half-beat grid";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate pitch at an onset";
        if (++perOnset[n.start] > 3) return "more than three notes at an onset";
    }
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["gc_degree_walk"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto r = monoRanks(in, v);
        if (r.empty() || r[0] != static_cast<int>(scaleIn(in).size()) / 2) return false;
        for (std::size_t k = 1; k < r.size(); ++k) {
            int d = std::abs(r[k] - r[k - 1]);
            if (d < 1 || d > 2) return false;              // an edge of the scale-step graph
            if (k >= 2 && r[k] == r[k - 2]) return false;  // non-backtracking
        }
        return true;
    };
    m["gc_chord_graph"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        const std::set<std::pair<int, int>> arcs = {{0, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 6}, {1, 4}, {1, 6}, {2, 5}, {2, 3},
                                                    {3, 4}, {3, 1}, {3, 0}, {3, 6}, {4, 0}, {4, 5}, {5, 1}, {5, 3}, {5, 4}, {6, 0}, {6, 2}};
        auto sp = scaleIn(in);
        int P = static_cast<int>(sp.size()), j0 = std::min(P / 3, P - 7);
        Row ds;
        for (int b = 0; b < in.bars; ++b) {
            Tick s = barStart(in, b), e = barStart(in, b + 1);
            Row ps;
            for (const auto& n : v) if (n.start >= s && n.start < e) { if (n.start != s || n.duration != e - s) return false; ps.push_back(n.pitch); }
            std::sort(ps.begin(), ps.end());
            int found = -1;
            for (int d = 0; d < 7 && found < 0; ++d) {
                Row want;
                for (int j = j0; j < P && want.size() < 3; ++j) {
                    int g = degreeOf(in, sp[static_cast<std::size_t>(j)]);
                    if (g == d || g == (d + 2) % 7 || g == (d + 4) % 7) want.push_back(sp[static_cast<std::size_t>(j)]);
                }
                if (want == ps) found = d;
            }
            if (found < 0) return false;
            ds.push_back(found);
        }
        if (ds.front() != 0 || ds.back() != 0) return false;
        for (std::size_t b = 1; b < ds.size(); ++b) if (!arcs.count({ds[b - 1], ds[b]})) return false;
        return true;
    };
    m["gc_path_motif"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        const std::vector<Row> shapes = {{0, 1, 2}, {0, 2, 1}, {0, -1, 1}, {0, 2, 3}, {0, 1, -1}};
        std::vector<Row> bars(static_cast<std::size_t>(in.bars));
        for (int b = 0; b < in.bars; ++b) if (!barLine(in, v, b, bars[static_cast<std::size_t>(b)]) || bars[static_cast<std::size_t>(b)].size() < 3) return false;
        Row shape = {0, bars[0][1] - bars[0][0], bars[0][2] - bars[0][0]};
        if (std::find(shapes.begin(), shapes.end(), shape) == shapes.end()) return false;
        for (int b = 0; b < in.bars; ++b) {
            const Row& r = bars[static_cast<std::size_t>(b)];
            if (r[1] - r[0] != shape[1] || r[2] - r[0] != shape[2]) return false;
            if (b + 1 == in.bars) { if (r.size() != 3) return false; continue; }
            Row path(r.begin() + 2, r.end());
            path.push_back(bars[static_cast<std::size_t>(b) + 1][0]);
            int hp = hops(path.front(), path.back());
            if (hp == 0) { if (path.size() != 2) return false; continue; }  // same position: empty connector (spec edge case)
            for (std::size_t i = 1; i < path.size(); ++i) { int d = std::abs(path[i] - path[i - 1]); if (d < 1 || d > 2) return false; }
            if (static_cast<int>(r.size()) - 3 != std::max(0, hp - 1)) return false;  // intermediates of a shortest path
            if (hp == 0 && r.size() != 3) return false;
        }
        return true;
    };
    m["gc_eulerian_phrase"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto r = monoRanks(in, v);
        if (r.size() < 10) return false;
        for (std::size_t k = 10; k < r.size(); ++k) if (r[k] != r[k - 10]) return false;  // period 10
        int base = *std::min_element(r.begin(), r.begin() + 10);
        if (r[0] != base) return false;
        gc::Graph k5{5, false, {}};
        for (int i = 0; i < 5; ++i) for (int j = i + 1; j < 5; ++j) k5.add(i, j);
        Row c;
        for (int k = 0; k <= 10; ++k) c.push_back(r[static_cast<std::size_t>(k % 10)] - base);
        return usesEachEdgeOnce(k5, c);
    };
    m["gc_spanning_tree_form"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        std::vector<Row> bars(static_cast<std::size_t>(in.bars));
        for (int b = 0; b < in.bars; ++b) if (!barLine(in, v, b, bars[static_cast<std::size_t>(b)]) || bars[static_cast<std::size_t>(b)].size() != 4) return false;
        int anchor = bars[0][0];
        for (const auto& shape : gc::formShapes()) {
            auto vars = gc::motifVariants(shape);
            auto dist = [&](int i, int j) { int w = 0; for (int k = 0; k < 4; ++k) w += std::abs(vars[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] - vars[static_cast<std::size_t>(j)][static_cast<std::size_t>(k)]); return w; };
            Row ids;
            for (const auto& r : bars) {
                int id = -1;
                for (int i = 0; i < 8; ++i) {
                    bool eq = true;
                    for (int k = 0; k < 4; ++k) eq = eq && r[static_cast<std::size_t>(k)] - anchor == vars[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)];
                    if (eq) id = i;
                }
                ids.push_back(id);
            }
            if (ids[0] != 0) continue;
            bool ok = true;
            long long weight = 0;
            for (std::size_t b = 1; ok && b < ids.size(); ++b) {
                if (b >= 8) { ok = ids[b] == ids[b - 8]; continue; }
                // Prim: the next vertex is the closest (then smallest) outside the tree so far
                std::set<int> tree(ids.begin(), ids.begin() + static_cast<long>(b));
                int best = -1, bw = 0;
                for (int x = 0; x < 8; ++x) {
                    if (tree.count(x)) continue;
                    int w = 1 << 30;
                    for (int y : tree) w = std::min(w, dist(x, y));
                    if (best < 0 || w < bw) { best = x; bw = w; }
                }
                ok = ids[b] == best;
                weight += bw;
            }
            if (!ok) continue;
            if (ids.size() >= 8) {  // the tree grown by the bar order is a minimum spanning tree (Kruskal oracle)
                gc::Graph g{8, false, {}};
                for (int i = 0; i < 8; ++i) for (int j = i + 1; j < 8; ++j) g.add(i, j, dist(i, j));
                bool conn = false;
                if (kruskalWeight(g, conn) != weight || !conn) continue;
            }
            return true;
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
std::string code(const Result<Row>& r) { return r.ok() ? std::string("ok") : r.error().code; }

}  // namespace

class TestGraphComposition : public QObject {
    Q_OBJECT
private slots:
    void shortestPathOracle();
    void eulerianCircuitOracle();
    void primOrderOracle();
    void disconnectedAndInvalidGraphsFail();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestGraphComposition::shortestPathOracle() {
    // Hand graph: 0-1 (4), 0-2 (1), 2-1 (2), 1-3 (1), 2-3 (5): shortest 0..3 is 0-2-1-3, weight 4.
    gc::Graph g{4, false, {}};
    g.add(0, 1, 4); g.add(0, 2, 1); g.add(2, 1, 2); g.add(1, 3, 1); g.add(2, 3, 5);
    QCOMPARE(gc::shortestPath(g, 0, 3).value(), (Row{0, 2, 1, 3}));
    QCOMPARE(gc::bfsDistances(g, 0), (Row{0, 1, 1, 2}));
    // scale-step graphs: every pair against brute force and the closed form ceil(d / 2)
    for (int n : {7, 8, 9}) {
        auto sg = gc::scaleStepGraph(n);
        for (int a = 0; a < n; ++a)
            for (int b = 0; b < n; ++b) {
                auto p = gc::shortestPath(sg, a, b);
                QVERIFY(p.ok());
                QCOMPARE(static_cast<long long>(p.value().size()) - 1, bruteShortest(sg, a, b));
                QCOMPARE(static_cast<int>(p.value().size()) - 1, hops(a, b));
                QCOMPARE(gc::bfsDistances(sg, a)[static_cast<std::size_t>(b)], hops(a, b));
                for (std::size_t i = 1; i < p.value().size(); ++i) { int d = std::abs(p.value()[i] - p.value()[i - 1]); QVERIFY(d == 1 || d == 2); }
            }
    }
}

void TestGraphComposition::eulerianCircuitOracle() {
    gc::Graph k5{5, false, {}};
    for (int i = 0; i < 5; ++i) for (int j = i + 1; j < 5; ++j) k5.add(i, j);
    auto c = gc::eulerianCircuit(k5, 0);
    QVERIFY(c.ok());
    QVERIFY(usesEachEdgeOnce(k5, c.value()));
    // a multigraph: triangle, two parallel extra edges 0-1 and self-loops at 0 and 1: degrees 6, 6, 2 (a loop counts twice)
    gc::Graph mg{3, false, {}};
    mg.add(0, 1); mg.add(1, 2); mg.add(2, 0); mg.add(0, 1); mg.add(0, 1); mg.add(0, 0); mg.add(1, 1);
    auto m2 = gc::eulerianCircuit(mg, 1);
    QVERIFY(m2.ok());
    QVERIFY(usesEachEdgeOnce(mg, m2.value()));
    QCOMPARE(m2.value().front(), 1);
}

void TestGraphComposition::primOrderOracle() {
    for (int seed = 1; seed <= 20; ++seed) {
        gc::Graph g{7, false, {}};
        for (int i = 0; i < 7; ++i) for (int j = i + 1; j < 7; ++j) g.add(i, j, 1 + (seed * (i + 3) * (j + 5)) % 9);
        auto o = gc::primOrder(g, 0);
        QVERIFY(o.ok());
        QCOMPARE(o.value().front(), 0);
        long long w = 0;
        for (std::size_t b = 1; b < o.value().size(); ++b) {
            int best = 1 << 30;
            for (std::size_t a = 0; a < b; ++a)
                for (const auto& e : g.edges)
                    if ((e.u == o.value()[a] && e.v == o.value()[b]) || (e.v == o.value()[a] && e.u == o.value()[b])) best = std::min(best, e.w);
            w += best;
        }
        bool conn = false;
        QCOMPARE(w, kruskalWeight(g, conn));
        QVERIFY(conn);
    }
    for (const auto& shape : gc::formShapes()) {  // eight distinct variants per shape
        auto vars = gc::motifVariants(shape);
        using Variant = std::array<int, 4>;
        const std::set<Variant> distinct(vars.begin(), vars.end());
        QCOMPARE(distinct.size(), std::size_t(8));
    }
}

void TestGraphComposition::disconnectedAndInvalidGraphsFail() {
    gc::Graph two{6, false, {}};  // two triangles
    two.add(0, 1); two.add(1, 2); two.add(2, 0); two.add(3, 4); two.add(4, 5); two.add(5, 3);
    QCOMPARE(code(gc::shortestPath(two, 0, 4)), std::string("graph.disconnected"));
    QCOMPARE(code(gc::eulerianCircuit(two, 0)), std::string("graph.disconnected"));
    QCOMPARE(code(gc::primOrder(two, 0)), std::string("graph.disconnected"));
    QCOMPARE(gc::bfsDistances(two, 0)[4], -1);
    // Königsberg (Euler 1736): four land masses, seven bridges, all degrees odd -> no Eulerian circuit
    gc::Graph k{4, false, {}};
    k.add(0, 1); k.add(0, 1); k.add(0, 2); k.add(0, 2); k.add(0, 3); k.add(1, 3); k.add(2, 3);
    QCOMPARE(code(gc::eulerianCircuit(k, 0)), std::string("graph.not_eulerian"));
    QCOMPARE(code(gc::eulerianCircuit(gc::functionalChordGraph(), 0)), std::string("graph.not_eulerian"));  // directed
    gc::Graph lonely{3, false, {}};
    lonely.add(0, 1); lonely.add(1, 0);
    QCOMPARE(code(gc::eulerianCircuit(lonely, 2)), std::string("graph.disconnected"));  // no edge at the start
    QCOMPARE(code(gc::shortestPath(two, 0, 9)), std::string("graph.bad_vertex"));
    QCOMPARE(code(gc::primOrder(two, -1)), std::string("graph.bad_vertex"));
    gc::Graph zero{2, false, {}};  // weights must be positive
    zero.add(0, 1, 0); zero.add(0, 1, 1);
    QCOMPARE(code(gc::shortestPath(zero, 0, 1)), std::string("graph.bad_vertex"));
    QCOMPARE(code(gc::eulerianCircuit(zero, 0)), std::string("graph.bad_vertex"));
    QCOMPARE(code(gc::primOrder(zero, 0)), std::string("graph.bad_vertex"));
    // the functional chord graph reaches the tonic from every triad within two chords
    gc::Graph rev{7, true, {}};
    for (const auto& e : gc::functionalChordGraph().edges) rev.add(e.v, e.u);
    for (int d : gc::bfsDistances(rev, 0)) QVERIFY(d >= 0 && d <= 2);
}

void TestGraphComposition::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("graph"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
    QVERIFY(GeneratorRegistry::builtin().info("gc_chord_graph").value().roles.front() == TrackRole::Piano);
    QVERIFY(GeneratorRegistry::builtin().info("gc_degree_walk").value().roles.front() == TrackRole::Lead);
}

void TestGraphComposition::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestGraphComposition::propertiesHoldAcrossSeedsAndContexts() {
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

void TestGraphComposition::propertyMatrixSeparatesStrategies() {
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

void TestGraphComposition::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("graph.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("graph.infeasible"));
        // 12 semitones, but a five-note scale has only six pitches there (C D E G A C)
        QCOMPARE(err(id, mkInput(makeContext(0, "major_pentatonic", 4, 4, {}), 60, 72)), std::string("graph.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("graph.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
    }
    QCOMPARE(err("gc_chord_graph", mkInput(makeContext(0, "major_pentatonic", 4, 4, {}), 48, 84)), std::string("graph.infeasible"));
    auto oneFour = mkInput(makeContext(2, "minor", 1, 4, {}));  // two half beats per bar
    QCOMPARE(err("gc_path_motif", oneFour), std::string("graph.infeasible"));
    QCOMPARE(err("gc_spanning_tree_form", oneFour), std::string("graph.infeasible"));
    QCOMPARE(err("gc_degree_walk", oneFour), std::string("ok"));
    RandomStream rng(1);
    auto u = gc::graphStrategy("gc_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "graph.unknown_strategy");
}

void TestGraphComposition::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(gc::graphStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestGraphComposition::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_graph_composition, TestGraphComposition)
#include "test_graph_composition.moc"
