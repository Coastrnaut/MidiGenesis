# Contract: `midigenesis/generators/instrument_idioms.h` (namespace `mg::gen::ii`)

```cpp
inline constexpr int kMinSpan = 12, kMaxSteps = 8192, kMaxFret = 12, kFretSpan = 3;
inline constexpr int kGuitarOpen[6] = {40, 45, 50, 55, 59, 64};
struct Range { int low; int high; };
Range instrumentRange(const std::string& id);              // piano 21-108, divisi 55-103, guitar 40-76, else 0-127
bool fingerable(std::vector<int> pitches);                 // one note per string, ascending, frets 0-12, fretted span <= 3
Result<std::vector<Note>> instrumentIdiomStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerInstrumentIdiomStrategies(GeneratorRegistry& r);
```

Strategies (category `idiom`, version 1, no parameters): `ii_piano_hands` (Piano), `ii_string_divisi` (Strings),
`ii_guitar_voicing` (Guitar), `ii_wind_breath` (Winds), `ii_brass_call_response` (Brass).

Errors: `idiom.infeasible`, `idiom.budget`, `idiom.unknown_strategy`.
