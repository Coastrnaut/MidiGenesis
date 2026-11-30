# Contract: `midigenesis/generators/arpeggio_extensions.h` (namespace `mg::gen::arpx`)

```cpp
inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 24;  // high - low
Result<std::vector<Note>> arpeggioExtension(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerArpeggioExtensionStrategies(GeneratorRegistry& r);
```

Strategies (category `arpeggio`, role Arpeggio; no parameters; version 1): `ax_pendulum_skip`,
`ax_alternating_inversion`, `ax_rhythmic_mask`, `ax_register_exchange`, `ax_interleaved_sets`, `ax_phase_shift`.

Errors: `arpeggio_ext.infeasible` (bars < 2, high - low < 24), `arpeggio_ext.unknown_strategy`.
