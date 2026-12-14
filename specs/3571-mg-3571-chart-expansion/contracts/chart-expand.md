# Contract: chart expansion (C++ API, include/midigenesis/mgl/chart.h)

- `Result<BuiltSong> expandChart(ChartDocument& doc, const ExpandOptions& = {})`: appends build remarks to
  `doc.problems`; error `chart.expand.unknown_drum_pitch`. Deterministic: same document and options, same result.
- `std::vector<std::uint8_t> writeSmf(const BuiltSong&)`: the builder's bytes; empty when `written` is false.
- `Composition toComposition(const BuiltSong&, const ChartDocument&)`: one track per lane, notes after the trim, every
  pattern note with `motifId = "chart:<event id>@<occurrence id>"`.
- `Result<CompileOutput> compileChart(std::string_view text, Dialect, const ExpandOptions& = {})`: read, expand, write.
- `kTimingRules == "mgchart-timing/1"`.
- Never reads files, the network or a reference MIDI.
