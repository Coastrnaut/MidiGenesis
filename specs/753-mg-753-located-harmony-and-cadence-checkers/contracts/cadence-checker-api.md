# Contract: cadence checker API (MG-753)

Header: include/midigenesis/theory/checkers_harmony.h (namespace `mg::theory`, Qt-free, no I/O). Readers: MG-756 seam
metrics, MG-757 studio theory CLI, E17. The reader-facing copy goes to
docs/lab/engineering/rounds/round6/contracts/cadence-checker.md at implement.

```cpp
struct SpanLabelOptions { double coverageFloor = 2.0 / 3.0; };
struct SpanLabel {
    enum class Status { Labelled, Unknown, Unlabelled } status;
    std::string roman;                 // vocabulary roman | "unknown" | ""
    std::string reason;                // "empty" | "no_template" | "low_coverage" | "tie" | ""
    int root = -1; std::string quality; std::vector<int> pitchClasses;
    double coverage = 0; int bass = -1; std::array<long long, 12> weights{};
    std::vector<std::pair<int, std::string>> tied;
};
SpanLabel labelSpan(const Composition& c, Tick start, Tick end, const KeySignature& key,
                    const std::vector<std::size_t>& voiceOrder, const SpanLabelOptions& o = {});

struct CadenceOptions {
    std::optional<std::vector<Tick>> phraseEnds;
    std::optional<std::vector<std::size_t>> voiceOrder;   // track indexes, highest first
    SpanLabelOptions label;
};
struct CadenceModeReport { /* data-model.md */ };
struct CadenceResult { CadenceModeReport realised; CadenceModeReport chordMap; };

CadenceModeReport checkCadencesChordMap(const Composition& c, const CadenceOptions& o = {});
Result<CadenceModeReport> checkCadencesRealised(const Composition& c, const analysis::KeyEstimateResult& notesOnlyKey,
                                                const CadenceOptions& o = {});
CadenceModeReport checkCadencesRealisedWithKey(const Composition& c, const KeySignature& supplied,
                                               const CadenceOptions& o = {});
Result<CadenceResult> checkCadences(const Composition& c, const CadenceOptions& o = {});
Json toJson(const CadenceModeReport& r);   // canonical, sorted keys
Json toJson(const CadenceResult& r);
```

Errors: `cadence.key_not_notes_only` (the key result's options.mode is not NotesOnly). No other error: every other
condition is a not-applicable entry.

Invariants:

- Realised reports read only tracks, sections, the time map and the options: two compositions that differ only in
  `chords`, `key`, `keyChanges` or `keyDeclared` give byte-identical `toJson(realised)` for the same key input.
- Chord-map reports read the chord map, the declared key and the bass and top pitches of the highest and lowest voice
  only.
- Every phrase end has exactly one finding or one location-level not-applicable entry per mode.
- `definitions_sha256` = c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8 (frozen; the test compares it
  with tests/r6/theory/fixtures/manifest.json).

Scope and limitations (research rulings, binding): reports with `scope: diagnostic_polyphonic` are diagnostics, not
product verdicts, until MG-874 item 2 (voice separation of polyphonic pad tracks); pop results are reported
separately from chorale results; an appoggiatura or other non-chord tone at a chord change is a known false-positive
class until MG-874 (`limitations: ["appoggiatura_at_tc"]`).

Family vs subtype (the frozen table decides the subtype; `family` = `cadenceName(classifyCadence(pen, fin))`):

| case | family | subtype |
|---|---|---|
| final V7 | half | none, `v7_final` |
| final V not in root position | half | none, `inverted_v_final` |
| V7 -> V (root position) | none | HC |
| minor v -> i | authentic | not checked: v is outside the minor vocabulary (`unknown_chord`) |
| viih7 -> I, iih7 -> V (any span with an `h` roman) | none (`parseRoman` has no `h` suffix, so classifyCadence returns none) | by the frozen table (viih7 -> I is none, `other`) |

Consumer rule (binding for MG-756 and E17/MG-785, spec FR-023): until MG-753 has passed with its harmonic-change
fixtures, song-level realised results are diagnostic only; afterwards, boundaries with scope `diagnostic_polyphonic` or
`diagnostic_unquantised` are excluded from primaries or reported separately with counts, never pooled silently.

Scoring of dev passages: MG-728 contracts/reference-cli.md "Shared exact-multiset scoring rule" (commit 481d4333).

No command line and no exit code (MG-757 adds `studio theory check` within the R6-061 classes).
