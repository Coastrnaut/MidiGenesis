# Contract: `midigenesis/generators/groove_algorithms.h` (namespace `mg::gen::groovealg`)

```cpp
std::vector<Note> grooveReference(const StrategyInput& in);  // deterministic, context only
Tick timingBound(const StrategyInput& in, double amount);     // floor(amount * pulse / 3)
Result<std::vector<Note>> applyGrooveAlgorithm(const std::string& id, const std::vector<Note>& notes,
                                               const StrategyInput& in, double amount, RandomStream& rng);
void registerGrooveAlgorithmStrategies(GeneratorRegistry& r);
```

Constants: `kMinRegister` 24, `kMinBars` 2, `kAutocorrelation` 0.9, `kGhostMaxVelocity` 40.

Strategies (category `groove`, roles Lead, Piano; parameter `amount` [0, 1] default 0.6; version 1):
`gv_accent_redistribution`, `gv_correlated_timing`, `gv_laid_back_bass`, `gv_push_pull`, `gv_swing_curve`,
`gv_ghost_variation`.