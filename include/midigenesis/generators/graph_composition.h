#pragma once
// MG-240 graph-based composition: a small exact graph library (breadth-first distances, Dijkstra shortest paths,
// Hierholzer Eulerian circuits, Prim spanning-tree order; typed failures for bad vertices, disconnected graphs and
// odd degrees) and five strategies built on it: a non-backtracking walk on the scale-step graph, a walk on a
// functional chord-transition graph that returns to the tonic, motif statements joined by shortest paths, an Eulerian
// traversal of every interval among five scale pitches, and a thematic form ordered by a minimum spanning tree over
// motif variants. Integer weights, deterministic tie-breaks, bounded loops. Pure C++20, no Qt.
// See specs/240-mg-240-graph-based-composition.
#include <array>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::gc {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;     // high - low
inline constexpr int kMaxSteps = 8192;  // half-beat steps per run

struct Edge { int u = 0, v = 0, w = 1; };
// Undirected (default) or directed multigraph on vertices 0..n-1 with positive integer weights.
struct Graph {
    int n = 0;
    bool directed = false;
    std::vector<Edge> edges;
    void add(int u, int v, int w = 1) { edges.push_back({u, v, w}); }
};

// Hop distances from s (-1 = unreachable).
std::vector<int> bfsDistances(const Graph& g, int s);
// Minimum-weight path s..t (Dijkstra); among equal-weight paths, the predecessor with the smaller index is kept.
// Errors: graph.bad_vertex, graph.disconnected.
Result<std::vector<int>> shortestPath(const Graph& g, int s, int t);
// Closed walk from `start` using every edge exactly once (Hierholzer; edges tried in insertion order).
// Errors: graph.bad_vertex, graph.not_eulerian (directed graph or odd degree), graph.disconnected (edges in more than
// one component, or none at start).
Result<std::vector<int>> eulerianCircuit(const Graph& g, int start);
// Vertices in the order Prim's algorithm adds them from `root` (ties: smaller vertex). Errors: graph.bad_vertex,
// graph.disconnected.
Result<std::vector<int>> primOrder(const Graph& g, int root);

// Scale-step graph on `vertices` consecutive scale positions: edges i ~ i + 1 and i ~ i + 2, weight 1.
Graph scaleStepGraph(int vertices);
// Directed functional chord-transition graph on diatonic triads 0 (I) .. 6 (vii), with I -> I as prolongation.
Graph functionalChordGraph();
// Motif shapes (scale offsets) used by the spanning-tree form, and the eight variants of a shape:
// base, +1, -1, inversion, retrograde, retrograde inversion, inversion +1, retrograde -1.
const std::vector<std::array<int, 4>>& formShapes();
std::vector<std::array<int, 4>> motifVariants(const std::array<int, 4>& shape);

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> graphStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the five MG-240 strategies (gc_*). Called at the end of registerBuiltinStrategies.
void registerGraphCompositionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::gc
