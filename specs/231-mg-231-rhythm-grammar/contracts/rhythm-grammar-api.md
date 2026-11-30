# Contract: `midigenesis/generators/rhythm_grammar.h` (namespace `mg::gen::rgram`)

```cpp
struct RhythmEvent { Tick start; Tick duration; int layer; int accent; };
struct RhythmFigure { Tick pulse; std::vector<RhythmEvent> events; };
Result<RhythmFigure> rhythmFigure(const std::string& id, const StrategyInput& in, RandomStream& rng);  // strategy's stream, params defaulted
void registerRhythmGrammarStrategies(GeneratorRegistry& r);
```

Constants: `kMinRegister` 24, `kMinBars` 2, `kRedraws` 16; velocities `kVelocity[3]` = {68, 92, 112}.

Strategies (category `rhythm`, roles Lead, Percussion; parameter `variant` [0, 2] default 0; version 1):
`rg_additive_grouping`, `rg_metric_displacement`, `rg_complementary`, `rg_hocket`, `rg_hemiola`, `rg_cross_rhythm`,
`rg_alternating_density`.