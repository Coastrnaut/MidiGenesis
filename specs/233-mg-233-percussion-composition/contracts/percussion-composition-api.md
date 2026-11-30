# Contract: `midigenesis/generators/percussion_composition.h` (namespace `mg::gen::perc`)

```cpp
struct KitEntry { std::string name; int key; int tomHeight; };
const std::vector<KitEntry>& kitMap();                       // 17 entries
Result<std::vector<Note>> percussionHits(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerPercussionCompositionStrategies(GeneratorRegistry& r);
```

Constants: `kMinBars` 2, `kLowestKey` 35, `kHighestKey` 81.

Strategies (category `drums`, roles Drums, Percussion; no parameters; version 1): `pc_call_response`, `pc_tom_fill`,
`pc_brush_accents`, `pc_breakbeat_variation`, `pc_ostinato_development`, `pc_phrase_boundary_fills`.