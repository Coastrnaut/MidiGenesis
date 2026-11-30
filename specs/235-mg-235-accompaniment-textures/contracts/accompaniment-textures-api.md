# Contract: `midigenesis/generators/accompaniment_textures.h` (namespace `mg::gen::accomp`)

```cpp
inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 24;  // high - low
Result<std::vector<Note>> accompanimentTexture(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerAccompanimentTextureStrategies(GeneratorRegistry& r);
```

Strategies (category `accompaniment`, roles Piano, Chords; no parameters; version 1): `at_stride`,
`at_ragtime_alternating`, `at_waltz`, `at_ostinato_development`, `at_broken_contrary`, `at_sparse_comping_response`.

Errors: `accompaniment.infeasible` (bars < 2, high - low < 24), `accompaniment.unknown_strategy`.
