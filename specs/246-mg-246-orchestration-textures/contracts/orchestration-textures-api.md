# Contract: `midigenesis/generators/orchestration_textures.h` (namespace `mg::gen::ot`)

```cpp
inline constexpr int kMinSpan = 12, kMaxSteps = 8192, kSparseMinBars = 4;
int bandOf(int rank, int positions, int bands);     // i with floor(iP/B) <= rank < floor((i+1)P/B)
int bandLow(int band, int positions, int bands);    // floor(iP/B)
int bandHigh(int band, int positions, int bands);   // floor((i+1)P/B) - 1
Result<std::vector<Note>> orchestrationTextureStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerOrchestrationTextureStrategies(GeneratorRegistry& r);
```

Strategies (category `orchestration`, role Strings; no parameters; version 1): `ot_register_partition`,
`ot_timbral_handoff`, `ot_octave_doubling`, `ot_antiphonal`, `ot_sparse_to_dense`, `ot_melody_foreground`.

Errors: `orch.infeasible`, `orch.budget`, `orch.unknown_strategy`.
