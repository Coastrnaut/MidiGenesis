# Contract: `midigenesis/generators/graph_composition.h` (namespace `mg::gen::gc`)

```cpp
inline constexpr int kMinBars = 2, kMinSpan = 12, kMaxSteps = 8192;
struct Edge { int u, v, w; };
struct Graph { int n; bool directed; std::vector<Edge> edges; void add(int u, int v, int w = 1); };
std::vector<int> bfsDistances(const Graph& g, int s);                 // -1 unreachable
Result<std::vector<int>> shortestPath(const Graph& g, int s, int t);   // graph.bad_vertex | graph.disconnected
Result<std::vector<int>> eulerianCircuit(const Graph& g, int start);   // graph.bad_vertex | graph.not_eulerian | graph.disconnected
Result<std::vector<int>> primOrder(const Graph& g, int root);          // graph.bad_vertex | graph.disconnected
Graph scaleStepGraph(int vertices);
Graph functionalChordGraph();
const std::vector<std::array<int, 4>>& formShapes();
std::vector<std::array<int, 4>> motifVariants(const std::array<int, 4>& shape);
Result<std::vector<Note>> graphStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerGraphCompositionStrategies(GeneratorRegistry& r);
```

Strategies (category `graph`; version 1; no parameters): `gc_degree_walk` (Lead), `gc_chord_graph` (Piano, Chords,
Pad, Strings), `gc_path_motif`, `gc_eulerian_phrase`, `gc_spanning_tree_form` (Lead).

Strategy errors: `graph.infeasible` (bars < 2, span < 12, P < 7, N < 4 where needed, non-heptatonic scale for the chord
graph), `graph.budget` (> 8192 steps), `graph.unknown_strategy`.
