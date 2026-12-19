# Data model: MG-1472

- `enum class BarHarmonyState { Analysed, NoChordData, Unanalysed }`; names "analysed", "no chord data", "unanalysed".
- `enum class LabelMark { Authored, Inferred }`; names "authored", "inferred".
- `OverlayBar { int bar /*1-based*/; std::vector<ChordEvent> authored; std::optional<ChordEvent> analysed; BarHarmonyState state; }`
  — `analysed` present iff state == Analysed; it spans the bar and has `estimated = true`.
- `HarmonyOverlay { std::vector<OverlayBar> bars; }` — one row per song bar.
- `HarmonyPassage { BarHarmonyState state; int firstBar /*1-based*/; int bars; }`.
- `SpellingExplanation { std::string keySignature, scaleDegree, chosen, rule; bool conflict; std::string text; }`.
