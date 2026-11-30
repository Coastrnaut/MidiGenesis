# Contract: `midigenesis/generators/tonal_motion.h` (namespace `mg::gen::tonal`)

```cpp
struct KeySegment { Tick start; Tick end; int tonic; bool minor; std::string kind; };  // kind: "key" | "tonicization"
struct CadenceBoundary { Tick at; std::size_t segment; };
struct TonalPlan { std::vector<KeySegment> segments; std::vector<prog::HarmonySpan> chords; std::vector<CadenceBoundary> cadences; };
Result<TonalPlan> tonalPlan(const std::string& id, const StrategyInput& in, RandomStream& rng);  // same stream as the strategy
void registerTonalMotionStrategies(GeneratorRegistry& r);
```

Additive MG-227 API: `Result<std::vector<Note>> prog::renderHarmonicMap(const StrategyInput&, RandomStream&, const std::vector<HarmonySpan>&, bool pedal, const voicelead::Objective& extra = {})`.

Errors: `tonal.infeasible`, `tonal.unsupported_key`, `tonal.unknown_strategy`.

Strategies (category `tonal`, roles Piano, Chords, Pad, Strings, version 1):

| id | parameters |
|---|---|
| `tm_pivot_modulation` | (none) |
| `tm_common_tone_modulation` | (none) |
| `tm_direct_modulation` | (none) |
| `tm_sequential_modulation` | step 1..5 (2) |
| `tm_tonicization` | (none) |
| `tm_return_to_tonic` | (none) |
