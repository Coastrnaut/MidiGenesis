# Contract: `midigenesis/generators/reaction_automata.h` (namespace `mg::gen::ra`)

```cpp
inline constexpr int kMinBars = 2, kMinSpan = 12, kMaxSteps = 8192;
inline constexpr int kGsScale = 4096, kGsUpdatesPerBar = 20, kGsThreshold = 512, kGsReseedBelow = 256;
struct GsState { std::vector<int> u, v; };
GsState grayScottUpdate(const GsState& s);                          // one update on the ring
std::vector<std::vector<int>> grayScottBars(int cells, int c0, int bars);  // v after each bar (reseed applied between bars)
std::vector<int> excitableUpdate(const std::vector<int>& s);         // Greenberg-Hastings, states 0..4
std::vector<std::vector<int>> excitableRun(int cells, int pacemaker, int period, int steps);  // state sounded at each step
std::vector<int> ecaUpdate(const std::vector<int>& x, int rule);     // first-order elementary rule on the ring
std::vector<int> reversibleNext(const std::vector<int>& prev, const std::vector<int>& cur, int rule);  // f(cur) XOR prev
std::vector<int> cyclicUpdate(const std::vector<int>& s, int n);
std::vector<std::vector<int>> coupledRun(std::vector<int> phases, int period, int coupling, int steps);  // voices firing per step
Result<std::vector<Note>> automataStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerReactionAutomataStrategies(GeneratorRegistry& r);
```

Strategies (category `automata`, role Lead; no parameters; version 1): `ra_gray_scott_rhythm`, `ra_excitable_ring`,
`ra_reversible_palindrome`, `ra_cyclic_waves`, `ra_coupled_cells`.

Errors: `automata.infeasible` (bars < 2, high - low < 12), `automata.budget` (steps > 8192), `automata.unknown_strategy`.
