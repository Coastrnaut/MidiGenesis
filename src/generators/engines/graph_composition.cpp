// MG-240 graph-based composition (see graph_composition.h). Original implementation of textbook graph algorithms.
#include "midigenesis/generators/graph_composition.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>

#include "../strategy_support.h"

namespace mg::gen::gc {

namespace {
using Row = std::vector<int>;
using RR = Result<Row>;
// Adjacency as (neighbour, edge id) in edge insertion order; undirected edges appear at both ends (a self-loop twice).
std::vector<std::vector<std::pair<int, int>>> adjacency(const Graph& g, bool asUndirected) {
    std::vector<std::vector<std::pair<int, int>>> a(static_cast<std::size_t>(g.n));
    for (std::size_t i = 0; i < g.edges.size(); ++i) {
        const Edge& e = g.edges[i];
        a[static_cast<std::size_t>(e.u)].push_back({e.v, static_cast<int>(i)});
        if (!g.directed || asUndirected) a[static_cast<std::size_t>(e.v)].push_back({e.u, static_cast<int>(i)});
    }
    return a;
}
bool valid(const Graph& g, int v) { return v >= 0 && v < g.n; }
bool validEdges(const Graph& g) {
    for (const auto& e : g.edges) if (!valid(g, e.u) || !valid(g, e.v) || e.w < 1) return false;
    return true;
}
}  // namespace

Row bfsDistances(const Graph& g, int s) {
    Row d(static_cast<std::size_t>(std::max(g.n, 0)), -1);
    if (!valid(g, s) || !validEdges(g)) return d;
    auto adj = adjacency(g, false);
    Row queue = {s};
    d[static_cast<std::size_t>(s)] = 0;
    for (std::size_t head = 0; head < queue.size(); ++head) {
        int u = queue[head];
        for (auto [v, id] : adj[static_cast<std::size_t>(u)])
            if (d[static_cast<std::size_t>(v)] < 0) { d[static_cast<std::size_t>(v)] = d[static_cast<std::size_t>(u)] + 1; queue.push_back(v); }
    }
    return d;
}

RR shortestPath(const Graph& g, int s, int t) {
    if (!valid(g, s) || !valid(g, t) || !validEdges(g)) return RR::fail("graph.bad_vertex", "vertex or edge outside the graph");
    const std::int64_t inf = std::numeric_limits<std::int64_t>::max();
    std::vector<std::int64_t> dist(static_cast<std::size_t>(g.n), inf);
    Row pred(static_cast<std::size_t>(g.n), -1);
    std::vector<bool> done(static_cast<std::size_t>(g.n), false);
    auto adj = adjacency(g, false);
    dist[static_cast<std::size_t>(s)] = 0;
    for (int it = 0; it < g.n; ++it) {
        int u = -1;
        for (int v = 0; v < g.n; ++v)
            if (!done[static_cast<std::size_t>(v)] && dist[static_cast<std::size_t>(v)] != inf && (u < 0 || dist[static_cast<std::size_t>(v)] < dist[static_cast<std::size_t>(u)])) u = v;
        if (u < 0) break;
        done[static_cast<std::size_t>(u)] = true;
        for (auto [v, id] : adj[static_cast<std::size_t>(u)]) {
            std::int64_t nd = dist[static_cast<std::size_t>(u)] + g.edges[static_cast<std::size_t>(id)].w;
            auto vi = static_cast<std::size_t>(v);
            if (!done[vi] && (nd < dist[vi] || (nd == dist[vi] && u < pred[vi]))) { dist[vi] = nd; pred[vi] = u; }
        }
    }
    if (dist[static_cast<std::size_t>(t)] == inf) return RR::fail("graph.disconnected", "no path between the two vertices");
    Row path = {t};
    while (path.back() != s) path.push_back(pred[static_cast<std::size_t>(path.back())]);
    std::reverse(path.begin(), path.end());
    return path;
}

RR eulerianCircuit(const Graph& g, int start) {
    if (!valid(g, start) || !validEdges(g)) return RR::fail("graph.bad_vertex", "vertex or edge outside the graph");
    if (g.directed) return RR::fail("graph.not_eulerian", "Eulerian circuits are computed for undirected graphs only");
    auto adj = adjacency(g, true);
    for (const auto& a : adj) if (a.size() % 2 != 0) return RR::fail("graph.not_eulerian", "a vertex has odd degree");
    if (g.edges.empty() || adj[static_cast<std::size_t>(start)].empty()) return RR::fail("graph.disconnected", "no edge at the start vertex");
    auto d = bfsDistances(Graph{g.n, false, g.edges}, start);
    for (int v = 0; v < g.n; ++v)
        if (!adj[static_cast<std::size_t>(v)].empty() && d[static_cast<std::size_t>(v)] < 0) return RR::fail("graph.disconnected", "edges lie in more than one component");
    std::vector<bool> used(g.edges.size(), false);
    std::vector<std::size_t> next(static_cast<std::size_t>(g.n), 0);
    Row stack = {start}, circuit;
    while (!stack.empty()) {  // each edge is consumed once: at most |E| pushes
        auto u = static_cast<std::size_t>(stack.back());
        while (next[u] < adj[u].size() && used[static_cast<std::size_t>(adj[u][next[u]].second)]) ++next[u];
        if (next[u] == adj[u].size()) { circuit.push_back(stack.back()); stack.pop_back(); continue; }
        auto [v, id] = adj[u][next[u]];
        used[static_cast<std::size_t>(id)] = true;
        stack.push_back(v);
    }
    std::reverse(circuit.begin(), circuit.end());
    return circuit;
}

RR primOrder(const Graph& g, int root) {
    if (!valid(g, root) || !validEdges(g)) return RR::fail("graph.bad_vertex", "vertex or edge outside the graph");
    const std::int64_t inf = std::numeric_limits<std::int64_t>::max();
    std::vector<std::int64_t> best(static_cast<std::size_t>(g.n), inf);
    std::vector<bool> in(static_cast<std::size_t>(g.n), false);
    auto adj = adjacency(g, true);
    Row order;
    best[static_cast<std::size_t>(root)] = 0;
    for (int it = 0; it < g.n; ++it) {
        int u = -1;
        for (int v = 0; v < g.n; ++v)
            if (!in[static_cast<std::size_t>(v)] && best[static_cast<std::size_t>(v)] != inf && (u < 0 || best[static_cast<std::size_t>(v)] < best[static_cast<std::size_t>(u)])) u = v;
        if (u < 0) return RR::fail("graph.disconnected", "the graph has more than one component");
        in[static_cast<std::size_t>(u)] = true;
        order.push_back(u);
        for (auto [v, id] : adj[static_cast<std::size_t>(u)])
            best[static_cast<std::size_t>(v)] = std::min<std::int64_t>(best[static_cast<std::size_t>(v)], g.edges[static_cast<std::size_t>(id)].w);
    }
    return order;
}

Graph scaleStepGraph(int vertices) {
    Graph g{vertices, false, {}};
    for (int i = 0; i < vertices; ++i) {
        if (i + 1 < vertices) g.add(i, i + 1);
        if (i + 2 < vertices) g.add(i, i + 2);
    }
    return g;
}

Graph functionalChordGraph() {
    Graph g{7, true, {}};
    const Row succ[7] = {{0, 1, 2, 3, 4, 5, 6}, {4, 6}, {5, 3}, {4, 1, 0, 6}, {0, 5}, {1, 3, 4}, {0, 2}};
    for (int u = 0; u < 7; ++u) for (int v : succ[u]) g.add(u, v);
    return g;
}

const std::vector<std::array<int, 4>>& formShapes() {
    static const std::vector<std::array<int, 4>> s = {{0, 1, 2, 1}, {0, 2, 1, 2}, {0, 1, 0, 2}, {0, 2, 1, 0}};
    return s;
}
std::vector<std::array<int, 4>> motifVariants(const std::array<int, 4>& m) {
    auto add = [](std::array<int, 4> a, int d) { for (int& x : a) x += d; return a; };
    auto inv = [](std::array<int, 4> a) { for (int& x : a) x = -x; return a; };
    auto ret = [](std::array<int, 4> a) { std::reverse(a.begin(), a.end()); return a; };
    return {m, add(m, 1), add(m, -1), inv(m), ret(m), ret(inv(m)), add(inv(m), 1), add(ret(m), -1)};
}

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using Notes = std::vector<Note>;
using RV = Result<Notes>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0, t0 = 0, bar = 0;
    int N = 0, steps = 0;
    Row sp;
    Tick at(int k) const { return t0 + k * h; }
    Tick barAt(int b) const { return in.ctx.barTick(in.startBar + b); }
};
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }
int P(const Grid& g) { return static_cast<int>(g.sp.size()); }
const int& pitch(const Grid& g, int i) { return g.sp[static_cast<std::size_t>(i)]; }

// Non-backtracking walk on the scale-step graph from the middle scale pitch.
RV degreeWalk(const Grid& g, RandomStream& rng) {
    auto adj = adjacency(scaleStepGraph(P(g)), false);
    int cur = P(g) / 2, prev = -1;
    Notes out;
    for (int k = 0; k < g.steps; ++k) {
        out.push_back(mk(g.at(k), g.h, pitch(g, cur), k % g.N == 0 ? 92 : 78));
        Row cands;
        for (auto [v, id] : adj[static_cast<std::size_t>(cur)]) if (v != prev) cands.push_back(v);
        std::sort(cands.begin(), cands.end());
        if (cands.empty()) return RV::fail("graph.disconnected", "the walk reached a vertex without a forward edge");
        prev = cur;
        cur = cands[static_cast<std::size_t>(pick(rng, cands.size()))];
    }
    return out;
}

// Diatonic triad on degree d: the first three register scale pitches from index j0 with degree d, d + 2 or d + 4.
Row triad(const Grid& g, int d) {
    int j0 = std::min(P(g) / 3, P(g) - 7);
    Row v;
    for (int j = j0; j < P(g) && v.size() < 3; ++j) {
        int deg = ((degreeIndex(g.in, pitch(g, j)) % 7) + 7) % 7;
        if (deg == d || deg == (d + 2) % 7 || deg == (d + 4) % 7) v.push_back(pitch(g, j));
    }
    return v;
}
// Walk on the functional chord graph from I, choosing only successors that can still reach I by the last bar.
RV chordGraph(const Grid& g, RandomStream& rng) {
    if (scaleSize(g.in) != 7) return RV::fail("graph.infeasible", "the chord-transition graph needs a seven-note scale");
    Graph cg = functionalChordGraph(), rev{7, true, {}};
    for (const auto& e : cg.edges) rev.add(e.v, e.u);
    auto toI = bfsDistances(rev, 0);
    auto adj = adjacency(cg, false);
    int cur = 0, B = g.in.bars;
    Notes out;
    for (int b = 0; b < B; ++b) {
        if (b > 0) {
            Row cands;
            for (auto [v, id] : adj[static_cast<std::size_t>(cur)]) if (toI[static_cast<std::size_t>(v)] >= 0 && toI[static_cast<std::size_t>(v)] <= B - 1 - b) cands.push_back(v);
            std::sort(cands.begin(), cands.end());
            cands.erase(std::unique(cands.begin(), cands.end()), cands.end());
            if (cands.empty()) return RV::fail("graph.disconnected", "the tonic cannot be reached in the remaining bars");
            cur = cands[static_cast<std::size_t>(pick(rng, cands.size()))];
        }
        Tick s = g.barAt(b), e = g.barAt(b + 1);
        for (int p : triad(g, cur)) out.push_back(mk(s, e - s, p, 72));
    }
    return out;
}

// Motif statements joined by shortest paths in the scale-step graph.
RV pathMotif(const Grid& g, RandomStream& rng) {
    static const Row shapes[] = {{0, 1, 2}, {0, 2, 1}, {0, -1, 1}, {0, 2, 3}, {0, 1, -1}};
    const Row& m = shapes[pick(rng, 5)];
    int lo = *std::min_element(m.begin(), m.end()), hi = *std::max_element(m.begin(), m.end());
    if (g.N < 4) return RV::fail("graph.infeasible", "the path motif needs at least four half beats per bar");
    Graph sg = scaleStepGraph(P(g));
    int t = -lo + pick(rng, static_cast<std::size_t>(P(g) - hi + lo));
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        Row line = {t + m[0], t + m[1], t + m[2]};
        int nextT = t;
        if (b + 1 < g.in.bars) {
            int a = t + m[2];
            auto d = bfsDistances(sg, a);
            Row cands;
            for (int c = -lo; c <= P(g) - 1 - hi; ++c) if (d[static_cast<std::size_t>(c)] >= 0 && std::max(0, d[static_cast<std::size_t>(c)] - 1) <= g.N - 3) cands.push_back(c);
            nextT = cands[static_cast<std::size_t>(pick(rng, cands.size()))];
            auto path = shortestPath(sg, a, nextT);
            if (!path) return path.error();
            for (std::size_t i = 1; i + 1 < path.value().size(); ++i) line.push_back(path.value()[i]);
        }
        Tick s = g.barAt(b), e = g.barAt(b + 1);
        for (std::size_t i = 0; i < line.size(); ++i) {
            Tick t0 = s + static_cast<Tick>(i) * g.h;
            out.push_back(mk(t0, i + 1 == line.size() ? e - t0 : g.h, pitch(g, line[i]), i == 0 ? 92 : 80));
        }
        t = nextT;
    }
    return out;
}

// Every interval among five consecutive scale pitches exactly once per phrase (Eulerian circuit of K5).
RV eulerianPhrase(const Grid& g, RandomStream& rng) {
    int base = pick(rng, static_cast<std::size_t>(P(g) - 4));
    std::vector<Edge> es;
    for (int i = 0; i < 5; ++i) for (int j = i + 1; j < 5; ++j) es.push_back({i, j, 1});
    for (std::size_t i = es.size(); i > 1; --i) std::swap(es[i - 1], es[static_cast<std::size_t>(pick(rng, i))]);  // seeded edge order
    auto c = eulerianCircuit(Graph{5, false, es}, 0);
    if (!c) return c.error();
    Notes out;
    for (int k = 0; k < g.steps; ++k)
        out.push_back(mk(g.at(k), g.h, pitch(g, base + c.value()[static_cast<std::size_t>(k % 10)]), k % 10 == 0 ? 94 : 78));
    return out;
}

// Bars follow the order in which Prim's algorithm grows a minimum spanning tree over eight motif variants
// (weights: L1 distance between scale-offset vectors), cycling after eight bars.
RV spanningTreeForm(const Grid& g, RandomStream& rng) {
    if (g.N < 4) return RV::fail("graph.infeasible", "the spanning-tree form needs at least four half beats per bar");
    auto vars = motifVariants(formShapes()[static_cast<std::size_t>(pick(rng, formShapes().size()))]);
    Graph tg{8, false, {}};
    for (int i = 0; i < 8; ++i)
        for (int j = i + 1; j < 8; ++j) {
            int w = 0;
            for (int k = 0; k < 4; ++k) w += std::abs(vars[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] - vars[static_cast<std::size_t>(j)][static_cast<std::size_t>(k)]);
            tg.add(i, j, w);
        }
    auto order = primOrder(tg, 0);
    if (!order) return order.error();
    int lo = 0, hi = 0;
    for (const auto& v : vars) for (int x : v) { lo = std::min(lo, x); hi = std::max(hi, x); }
    int anchor = std::clamp(P(g) / 2, -lo, P(g) - 1 - hi);
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        const auto& v = vars[static_cast<std::size_t>(order.value()[static_cast<std::size_t>(b % 8)])];
        Tick s = g.barAt(b), e = g.barAt(b + 1);
        for (int k = 0; k < 4; ++k) {
            Tick t0 = s + k * g.h;
            out.push_back(mk(t0, k == 3 ? e - t0 : g.h, pitch(g, anchor + v[static_cast<std::size_t>(k)]), k == 0 ? 92 : 80));
        }
    }
    return out;
}

using Fn = RV (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"gc_degree_walk", degreeWalk},       {"gc_chord_graph", chordGraph},
        {"gc_path_motif", pathMotif},         {"gc_eulerian_phrase", eulerianPhrase},
        {"gc_spanning_tree_form", spanningTreeForm},
    };
    return m;
}
}  // namespace

Result<Notes> graphStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("graph.unknown_strategy", "no graph strategy '" + id + "'");
    if (in.bars < kMinBars) return RV::fail("graph.infeasible", "graph strategies need at least two bars");
    if (in.high - in.low < kMinSpan) return RV::fail("graph.infeasible", "graph strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    g.t0 = spanStart(in);
    Tick total = spanEnd(in) - g.t0;
    if (total / g.h > kMaxSteps) return RV::fail("graph.budget", "graph strategies render at most 8192 half-beat steps");
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - g.t0) / g.h);
    g.steps = static_cast<int>(total / g.h);
    g.sp = scalePitches(in);
    if (static_cast<int>(g.sp.size()) < 7) return RV::fail("graph.infeasible", "graph strategies need at least seven scale pitches in the register");
    auto r = it->second(g, rng);
    if (!r) return r;
    Notes out = std::move(r.value());
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerGraphCompositionStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> lead = {TrackRole::Lead};
    const std::vector<TrackRole> chords = {TrackRole::Piano, TrackRole::Chords, TrackRole::Pad, TrackRole::Strings};
    struct Def { const char* id; const char* name; const std::vector<TrackRole>* roles; const char* desc; const char* src; };
    const Def defs[] = {
        {"gc_degree_walk", "Scale-graph walk", &lead,
         "Non-backtracking random walk on the scale-step graph (steps and thirds) of the register.", "graph walk on scale positions"},
        {"gc_chord_graph", "Chord-transition graph", &chords,
         "One diatonic triad per bar walking a functional chord-transition graph from the tonic and back, steered by distances to the tonic.",
         "functional chord-transition table (common-practice tendencies, own summary); breadth-first distances"},
        {"gc_path_motif", "Shortest-path motif", &lead,
         "A three-note motif per bar, consecutive statements joined by a shortest path on the scale-step graph.", "Dijkstra (1959) shortest paths"},
        {"gc_eulerian_phrase", "Eulerian phrase", &lead,
         "A ten-note phrase using every interval among five scale pitches exactly once (Eulerian circuit of K5), repeated.",
         "Eulerian circuits (Euler 1736; Hierholzer 1873)"},
        {"gc_spanning_tree_form", "Spanning-tree form", &lead,
         "Eight variants of a motif, bar order following Prim's growth of a minimum spanning tree over their distances.",
         "minimum spanning trees (Prim 1957; Kruskal 1956)"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "graph", *d.roles, d.desc, std::string(d.src) + "; original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return graphStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::gc
