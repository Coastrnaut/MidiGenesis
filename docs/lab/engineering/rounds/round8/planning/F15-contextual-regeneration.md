# R8F15 planning note: context-aware regional regeneration

Status: static planning, no MG ids yet. Group G3, slot-5, branch round8/plan-g3-f19. Temporary note: folds into the
feature specs when ids exist, then deleted. Source: round8-master-plan.md §5.1.1 DEV-X3, §6 R8F15, §6.2 F15 ACs, §7
DEV scenario 02. Builds on the F14 note (same folder). Code read at e2e2415c6.

## 1. Scope

Handle: "Read minimal neighboring phrase/motif, harmony and other role onsets, preserve identical locks and resource
policy as B. Use current generator family, no elaborate search. Define boundary and empty-context/conflict behavior.
Compare basic vs contextual fairly through kit, actual MIDI, no assumption C wins." Exit: hard locks equal both arms,
predeclared boundary/required-change checks, all outcomes, retain simpler B if no value.

Arm B = F14's `regenerateRegion` (safe, context-free apart from the song's chord map). Arm C = the same call with an
optional read-only `RegionContext`. Same seed, scope, locks, strategy and resources.

## 2. Current-code facts (file:line)

- `src/generators/edit.cpp:138-139` regen builds `gen::Context {timeMap, key, chords}` from the whole song, so arm B
  already sees the **full chord map** including chords after the region. It does not see neighbor notes, motifs,
  cadence cues or other roles.
- `include/midigenesis/generators/generators.h:18-26` `Context {timeMap, key, chords, chordAt}`.
- `include/midigenesis/generators/math.h:41-52` `CadenceCue`, `FormCue {sectionIndex, sectionCount, tension,
  cadences}`; `math.h:56` `EngineMode {Default, BoundaryAware}` and `:64` `applyBoundaryClose` (closing tone held to
  cell end). Only `ne_*`/`phrase_*` engines read `FormCue`; regen leaves it empty.
- `include/midigenesis/arrange/motif_lane.h:23-75` `buildMotifLane`, `relateToMotif`: read-only exact motif relations
  from `Composition::motifs` and `Note::motifId` tags (no pattern discovery; untagged notes are not motif material).
- `include/midigenesis/generators/generators.h:155-158` `recurTheme`, `motifSimilarity` (transposition-tolerant
  similarity, a product helper; not an oracle).
- `include/midigenesis/analysis/seam_metrics.h:2-19` MG-756 seam metrics are a frozen research instrument
  ("boundary-aware engines never call these functions", governance.r6_seam_contract_frozen). F15 must not call or
  modify them, and must not use them as its oracle.
- `src/orchestration/variant_jobs.cpp:332-347` the variant generator calls regen on a copy; arm C would be a second
  generator mode here.

## 3. Proposed design

### 3.1 Context type (mg_core, read-only, owned values)

```cpp
namespace mg::edit {
struct NeighborPhrase {                 // up to N beats before a and after b on the same track, owned copies
    std::vector<Note> before, after;    // clipped to the window, original ticks
    std::string motifId;                // motif of a tagged occurrence touching the boundary, else empty
};
struct RegionContext {
    int version = 1;
    Tick a = 0, b = 0;                  // the F14 scope, half-open
    int windowBeats = 4;                // 1..8, how far context reaches
    std::optional<NeighborPhrase> phrase;            // empty at song start/end or empty neighbor
    std::optional<gen::CadenceCue> arrival;          // chord span starting at or ending at b, if any
    std::optional<gen::RhythmGuide> otherRoles;      // F18 type: onsets/accents of a declared role in [a, b)
    std::vector<std::string> unavailable;            // "phrase.before", "phrase.after", "motif", "rhythm" ...
};
Result<RegionContext> buildRegionContext(const Composition&, StableId track, Tick a, Tick b, const ContextOptions&);
}
```

- Built once from the base revision, before generation; never reads outside [0, song end) (AC04).
- `unavailable` records each missing part; the result report says "context unavailable: ..." (AC04: no fabricated
  motif).

### 3.2 How generation uses context (no new search)

Use only existing mechanisms, picked by the strategy's role:
- Harmony join (AC01): fill `StrategyInput::form.cadences` with `arrival` so `phrase_*`/`ne_*` engines and
  `applyBoundaryClose` land on the arrival targets; for other lead engines apply `applyBoundaryClose` after the run
  (opt-in, arm C only).
- Rhythm join (AC02): pass `otherRoles` as F18's `RhythmGuide` to guide-reading strategies (bass `bi_kick_lock`); for
  others, no change.
- Motif continuity (AC03): when `phrase.motifId` names a stored motif, offer the motif-transform strategies
  (`motif_transforms`, F16) the stored figure as the seed figure; relation checked afterwards with `relateToMotif`.
- Entry pitch: the first fresh note is placed within the existing range nearest the last `before` pitch only if the
  strategy allows (a post step identical to the current octave fold, so no new pitch logic).

### 3.3 Conflicts (AC05)

Context requirements are hard only when the user declared them (F13 `Basis::Explicit`). A hard requirement that
cannot be met with locked neighbors unchanged gives a typed refusal `regen.context_conflict` naming the conflict (e.g.
"arrival chord G7 needs B or D; hard register 60..64 excludes them"), with nothing changed (workspace hash equal).
Advisory context is dropped with a report line, never silently relaxed.

### 3.4 Fair comparison (AC06)

F46 operation ids `regenerate_basic@1` and `regenerate_contextual@1`, same `RegenSpec`, seed, locks, strategy and
budget; all attempts kept; analysis predeclared in the F46 definition. Product default stays arm B until a recorded
F46 decision promotes C for a use case (F19 `Promotion`).

## 4. Seams needed

- **F14**: atomic `regenerateRegion`, half-open scope, protected-note policy, `RegenReport`. F15 adds one optional
  parameter (`const RegionContext*` or an overload) and never re-implements safety.
- **F13**: `Finding` for context diagnostics (prepared/resolved join, displaced accent) and `Basis` for hard/advisory.
- **F18**: `RhythmGuide` and the guide field on `StrategyInput` (F18 lands it; F15 only fills it).
- **F16**: motif-figure seeding for motif strategies (AC03), and the motif relation check.
- **F19**: `Promotion` for any later default change. **F46**: KIT-01..05 for AC06.

## 5. File ownership and write order

Owns: new `include/midigenesis/edit/region_context.h` (or `generators/region_context.h`, follow F09 layout),
`src/generators/region_context.cpp`, `tests/core_standalone/region_context_check.cpp`, F15 fixtures, F46 operation
registration for the two arms.
Shared, in order: `src/generators/edit.cpp` / `edit.h`: **F14 then F15** (F15 adds the overload after F14 is merged);
`src/orchestration/variant_jobs.cpp`: **F14 then F20 then F15** (context mode); `include/midigenesis/generators/math.h`:
**F18 (guide field) then F15** (no further struct change planned; F15 reuses `form` and `guide`).

## 6. Independent oracle per AC (reviewer-written, 480 PPQ, hand tables; never seam metrics or product helpers)

- AC01: C major, bars 7-8 regenerated, locked G7 (bar 8) -> C (bar 9) and locked melody in bar 9. Oracle: table of
  allowed arrival pitch classes at bar 9 beat 1 and the leading-tone resolution rule; both arms keep every locked event
  (event diff); C's diagnostic reports prepared/resolved from notes. No expected winner.
- AC02: syncopated pickup at bar 4 "and of 4" and fixed accent at bar 6 beat 1; oracle tick table of onsets and
  accents at the boundary; checks inter-onset gap across a and b and accent coincidence; contrast allowed if requested.
- AC03: tagged hook in bars 1-2 and 5-6, region bars 3-4; oracle hand note pairs computing interval and rhythm
  relation of the new notes to the stored motif (own code, not `relateToMotif`); metadata tags alone never pass.
- AC04: region at bar 0 and at the last bar, and a track with no neighbor notes; expect `unavailable` entries, no read
  outside the song, same lock result as arm B.
- AC05: hard register that excludes every allowed arrival tone with locked neighbors; expect `regen.context_conflict`,
  workspace hash before == after; cancel leaves the workspace intact (shared with R8F16-AC05).
- AC06: F46 manifest check: both arms present for every planned unit, failures included, predeclared metric list
  hash unchanged after the run, anonymous pair files with key outside the listener folder.

## 7. Risks

- Context arm hides a quality claim; mitigated by B as default and F46 decisions per use case.
- Coupling to frozen seam instruments; mitigated by never calling them.

## 8. Open questions (recommended default in bold)

- Q1 Window: **4 beats each side, configurable 1..8**.
- Q2 API shape: **overload `regenerateRegion(c, spec, const RegionContext&)`**, B path untouched.
- Q3 Context for drums: **rhythm guide only from a declared role**; no implicit role choice.
