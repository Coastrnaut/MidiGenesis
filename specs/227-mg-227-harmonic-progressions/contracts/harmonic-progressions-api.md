# Contract: `midigenesis/generators/harmonic_progressions.h` (namespace `mg::gen::prog`)

```cpp
struct HarmonySpan { Tick start; Tick end; std::string roman; int root; std::vector<int> pcs; int bass; bool borrowed = false; };
// The map a strategy renders; `rng` must be the stream the strategy receives (registry: substream named by id).
Result<std::vector<HarmonySpan>> harmonicMap(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerHarmonicProgressionStrategies(GeneratorRegistry& r);
```

Errors: `harmony.no_harmony`, `harmony.infeasible`, `harmony.unknown_strategy`.

Strategies (category `progression`, roles Piano, Chords, Pad, Strings, version 1):

| id | parameters |
|---|---|
| `hp_circle_of_fifths` | sevenths 0..1 (0.35) |
| `hp_descending_thirds` | sevenths 0..1 (0.35) |
| `hp_ascending_fifths` | sevenths 0..1 (0.35) |
| `hp_pedal_point` | pedal 0..1 (0; below 0.5 tonic pedal, from 0.5 dominant pedal) |
| `hp_modal_interchange` | rate 0.2..1 (0.4) |
| `hp_secondary_dominant_chain` | length 2..5 (3) |
| `hp_deceptive_cadence` | (none) |
| `hp_chromatic_approach` | (none) |
