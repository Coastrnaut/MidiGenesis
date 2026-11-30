# Contract: `midigenesis/generators/transition_generation.h` (namespace `mg::gen::tr`)

```cpp
inline constexpr int kMinSpan = 12, kMaxSteps = 8192, kMaxWindowBars = 4;
inline constexpr int kToms[6] = {50, 48, 47, 45, 43, 41};
Result<Tick> windowStart(const StrategyInput& in);                 // window_bars from params (default 1)
std::vector<int> arrivalChord(const StrategyInput& in);            // chord at the boundary, else tonic triad
std::vector<std::vector<int>> pivotTriads(const StrategyInput& in, Tick ws);  // candidate triads (pitch classes)
Result<std::vector<Note>> transitionStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerTransitionStrategies(GeneratorRegistry& r);
```

Strategies (category `transition`, version 1, parameter `window_bars` [1, 4] default 1): `tr_pivot_bridge`,
`tr_rhythmic_thinning`, `tr_motif_pickup`, `tr_drum_fill` (role Drums), `tr_dropout`, `tr_register_sweep`,
`tr_energy_ramp` (role Lead).

Errors: `transition.infeasible`, `transition.budget`, `transition.unknown_strategy`.
