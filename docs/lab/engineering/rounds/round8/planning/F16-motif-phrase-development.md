# R8F16 planning note: motif identity and phrase development

Status: static planning, no MG ids yet. Group G3, slot-5, branch round8/plan-g3-f19. Temporary note: folds into the
feature specs when ids exist, then deleted. Source: round8-master-plan.md §3.2 (melody/motif reuse row), §3.4
priority 1, §5.1.1 DEV-X2, §6 R8F16, §6.2 F16 ACs. Code read at e2e2415c6.

## 1. Scope

Handle: "Audit MGL THEME/patch existing transformations; explicit source events and permitted relation,
transpose/rhythm/answer/augmentation/sequence where useful and supported. Preserve source and scope, range and phrase
constraints; actual event relationship not labels. No new DSL or Musical DNA visualization." Exit: hand interval/tick
fixtures, crossing/constraint refusal, paired actual variation and listening scope; user can reject.

So F16 is mostly **wiring and refusal rules** over existing transforms, applied to user-selected source events as a
scoped proposal through F14.

## 2. Current-code facts (file:line)

Three motif representations exist:
- `include/midigenesis/generators/generators.h:44-58` `Motif {id, degrees, durations, velocities}` with `invert`,
  `retrograde`, `augment`, `diminish`, `transpose` (degree steps), `sequence`, `placeMotif`, `toMotifDef`.
- `include/midigenesis/generators/motif_transforms.h:17-63` MG-223 `FigureNote {degree, onset, duration, velocity,
  locked}`, `Figure {notes, span}`, `validate` (`motif.invalid`), `fromMotif`, `place`, and about a dozen transforms
  (`expandIntervals`, `contractIntervals`, `rotatePitches`, `rotateRhythm`, `fragment`, `recombine`, `interpolate`,
  `displace`, `augmentRational`, `diminishRational`, `progressiveRhythm`, `reinterpretMeter` ...), each with a declared
  `identity` in `transformCatalog()` (`:32-38`, `:60`), registered as strategies (`:63`). Locked figure notes are kept.
- `include/midigenesis/mgl/ast.h:136-162` MGL `MotifTransform {op: transpose|invert|retrograde|augment|diminish|fragment,
  semitones, axis, factor, from, to}` and `ThemeStmt {name, from, motif, rhythm, development, intervals, transforms}`.
  `src/mgl/directives.cpp:148` `developStatement` (sequential / invert by statement number) used by
  `src/mgl/compiler.cpp:525-532`. **Out-of-range pitches are folded silently** by `foldMidi` (`directives.cpp:19-23`).
- `src/generators/math_engines.cpp:115-118` registry output is octave-folded into [low, high] silently for pitched roles.
  Both silent folds matter for AC01's "out-of-range transpose explicitly refused or permitted alternative".
- `src/generators/song.cpp:214-215, 284-300` song theme: `makeMotif`, `recurTheme` across chosen sections, octave-folded
  into the lead range (`:296-297`).
- `include/midigenesis/arrange/motif_lane.h:2-75` exact relation reading (`PitchRelation`, `RhythmRelation`,
  `UnknownReason`) from stored motifs and `Note::motifId` tags only.
- `src/generators/phrase_architecture.cpp:504-512` phrase structures (antecedent/consequent, truncation) as engines.
- MCP: `melody.vary`, `melody.apply_motif` (`src/mcp/melody_tools.cpp:239, 317`) produce proposals/candidates;
  `melody.motif`, `melody.phrase` exist.

## 3. Proposed design

### 3.1 One operation over selected source events

```cpp
namespace mg::edit {
enum class MotifRelationKind { TransposedAnswer, RhythmVariation, AlternateEnding, Augmentation, Diminution, Sequence };
struct MotifDevelopSpec {
    StableId sourceTrack; std::vector<StableId> sourceNotes;   // explicit source events (exact ids)
    StableId targetTrack; Tick targetStart, targetEnd;         // half-open target scope (F14 rules)
    MotifRelationKind relation; int steps = 0;                 // scale steps for answers/sequences
    int p = 1, q = 1;                                          // rational factor for augmentation/diminution
    int keepBeats = 0;                                         // AlternateEnding: beats of the source kept verbatim
    std::optional<std::pair<int,int>> hardRange;               // explicit only
    std::uint64_t seed = 1;
};
struct MotifDevelopReport { std::vector<std::string> log; std::string relationText; int folded = 0; };
Result<MotifDevelopReport> developMotif(Composition&, const MotifDevelopSpec&);   // atomic, F14 conventions
}
```

- Source events are converted to a `Figure` (degrees in the key in force, onsets relative to the first source onset);
  non-scale pitches carry a chromatic offset like `developStatement` does, or are refused (`motif.outside_scale`) if
  the relation needs pure degrees (open question Q2).
- Each relation maps to an existing function: TransposedAnswer -> `Motif::transpose`/degree shift; RhythmVariation ->
  `rotateRhythm`/`displace`/`progressiveRhythm`; AlternateEnding -> keep first `keepBeats`, regenerate the rest with the
  phrase engine via F14; Augmentation/Diminution -> `augmentRational`/`diminishRational`; Sequence -> `Motif::sequence`.
- Range: with `hardRange`, any note outside -> `motif.out_of_range` refusal listing the notes (AC01 negative); the user
  may request `allowOctaveFold`, which is then reported per note (`folded`). No silent fold in this path.
- Output notes are tagged with a new `motifId` and a `MotifDef` with provenance "developed from <source> by <relation>",
  so `motif_lane` reports the relation from events.
- Result goes through F14: target scope protection, atomic write-back, proposal + accept/undo, stale refusal.
- Crossing: target notes that cross the scope edge follow F14's policy; a development that would overrun the target end
  is refused (`motif.overrun`), never truncated (AC02 negative, AC05).

### 3.2 Imported motif (AC04)

Selection on a multi-voice imported track: if the selected notes contain simultaneous onsets, refuse with
`motif.ambiguous_selection` and ask for a single voice (top/bottom line choice offered), never guess. Private input
stays in the workspace; F46 exports nothing from it (provenance flag from F14-AC06).

### 3.3 MGL path

No new MGL syntax. The same refusal rule is offered to MGL as an opt-in diagnostic: `mgl.motif.folded` (warning) when
`foldMidi` changes a pitch; default compile output unchanged (preserves historical fixture hashes).

## 4. Seams needed

- **F14**: scope, protected notes, atomicity, proposal/undo, stale refusal (all of AC01-AC05 rely on it).
- **F13**: `Finding` for the landing condition (AC03: arrival tone evaluated from notes; intentional ambiguity advisory)
  and refusal reporting.
- **F15**: consumes F16's figure seeding for motif continuity (F16 provides `figureFromNotes`).
- **F19**: none directly; a recipe may later name a development preset (richer F19).
- **F17**: consumes `developMotif` for verse answers/transformed hook in arrangements.
- **F20**: audition of source vs variation (AC06).

## 5. File ownership and write order

Owns: new `include/midigenesis/generators/motif_develop.h`, `src/generators/motif_develop.cpp` (or under `edit/` per
F09), `tests/core_standalone/motif_develop_check.cpp`, F16 fixtures; adds `figureFromNotes` to
`include/midigenesis/generators/motif_transforms.h` / `src/generators/motif_transforms.cpp` (single writer: F16).
Shared, in order: `src/mgl/directives.cpp` (opt-in fold diagnostic): **F16 only**, after F07-F10 refactors of mgl;
`src/mcp/melody_tools.cpp` (an optional `relation` field on `melody.vary`): **F16 then F20**;
`src/generators/edit.cpp`: **not touched** (F16 calls F14's API). Does not touch song.cpp (F17/F18).

## 6. Independent oracle per AC (reviewer-written, 480 PPQ; own interval/tick arithmetic, not motif_lane)

- AC01: four-bar C-major hook C4 E4 G4 E4 | D4 F4 A4 F4 ... with a fixed rhythm; answer +4 scale steps in the next
  unlocked phrase. Oracle: hand note pairs (source pitch -> expected pitch, same durations and relative onsets); source
  events byte-identical. Negative: hard range 60..72 with an answer reaching 76 -> `motif.out_of_range`, workspace hash
  unchanged; with fold allowed, expected folded pitches listed.
- AC02: fixed contour, rhythm variation by rotate/displace; oracle tick table: duration sum equals phrase span, every
  duration >= 30 ticks (kMinFigureNote), no onset outside scope; protected notes equal. Negative: planted overrun and
  negative duration rejected.
- AC03: motif repeated, alternate final two beats requested; oracle: first `keepBeats` events identical, landing note
  pitch class in the hand table of the cadence chord; wrong cadence planted -> F13 finding; ambiguous landing advisory.
- AC04: hand-written two-voice SMF (owned synthetic); single-voice selection -> accompaniment generated, selected notes
  identical; simultaneous selection -> `motif.ambiguous_selection`; no export to F46 output.
- AC05 (shared with R8F15-AC05): constraint conflict -> typed refusal, no truncation, no unlock; cancel -> revision hash
  unchanged.
- AC06: listening task via F20/F46 packet; oracle is the manifest: ties/neither recorded, no promotion from a motif
  metric.

## 7. Risks

- Three motif representations: F16 adds only a converter, no fourth type.
- Changing MGL folding would move historical hashes: kept opt-in.

## 8. Open questions (recommended default in bold)

- Q1 Fold policy: **refuse by default when a hard range is declared; fold with a per-note report when allowed**.
- Q2 Chromatic source notes: **carry the chromatic offset like developStatement**, refuse only for relations that
  need pure degrees.
- Q3 Relation set v1: **TransposedAnswer, RhythmVariation, AlternateEnding** (pop needs); augmentation/diminution and
  sequence after POP-06.
