# Contract: harmony overlay (MG-1472)

```text
HarmonyOverlay harmonyOverlay(const Composition& song, int firstBar = 0, int bars = -1);   // bars -1: to the end
Status chooseAnalysedChord(Composition& song, const HarmonyOverlay& overlay, int bar);     // bar 1-based
LabelMark labelMark(const ChordEvent& chord);                                               // estimated -> Inferred
std::string labelMarkName(LabelMark m);
SpellingExplanation explainSpelling(const ChordEvent& chord, const KeySignature& key);
std::string harmonyTooltip();
std::vector<HarmonyPassage> harmonyPassages(const HarmonyOverlay& overlay);
std::string harmonyStateName(BarHarmonyState s);
std::string harmonyPassageText(const std::vector<HarmonyPassage>& passages);   // "<state>: bar <first> (<n> bar|bars)" per line
```

Errors of `chooseAnalysedChord`: `harmony.bad_bar` (outside the overlay), `harmony.no_analysis` (bar not Analysed).
Spelling text: `key signature: <a>; scale degree: <b>; chosen <c> (<rule>)` or `rules agree: <c>`; scale degree is
"none" when the chord has no roman numeral.
