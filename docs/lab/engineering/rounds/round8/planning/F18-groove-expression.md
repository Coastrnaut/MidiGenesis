# R8F18 planning note: groove, articulation and expressive role interaction

Status: static planning, no MG ids yet. Group G3, slot-5, branch round8/plan-g3-f19.
Source: round8-master-plan.md §3.2 (reuse matrix and code-inspection paragraph), §3.3 POP-02, §3.4, §5.1.1 DEV-X1,
§6 R8F18, §6.2 "F18 acceptance references", §11 G3. Code read at e2e2415c6.

## 1. Scope

Handle: "Prefer the smallest optional immutable typed rhythmic guide ... supplied to an eligible bass operation ...
Compare this with a narrow composition-level adapter; choose one seam after actual caller audit." Absent or disabled
guide takes the exact existing route. Groove, humanize and register/density post-processing must not silently defeat
the kick-bass relationship: verify the final events. No new controls or genres before POP-06; odd meter later.

Entry: F13 seam, F07-F10 shared refactor, F19 initial interface (the `coordinated` recipe flag), F46 foundation.
F20 basic audition is not a prerequisite.

| AC | Short form | Slice |
|---|---|---|
| R8F18-AC02 | Kick/bass shared accents plus complementary offbeats; displaced accent diagnosed; paired MIDI | 1 (pop seam) |
| R8F18-AC05 | Same region/seed, two explicit controls; role-specific density/dynamics differences; no silent tempo or protected edit | 2 |
| R8F18-AC01 | Swing: known PPQ, eighth pairs, deterministic offsets, downbeats kept, no negative ticks; hand tick table | 2 |
| R8F18-AC03 | Dynamics: velocity curve on accompaniment, locked lead exact; zero-velocity note-on misuse detected | 2 |
| R8F18-AC04 | Articulation: staccato/legato on repeated pitch, positive durations, documented overlap policy; no hanging note | 2 |
| R8F18-AC06 | 7/8 2+2+3 accents, grouping and loop length right, no implicit 4/4 | 3 (after POP-06) |

## 2. Current-code facts (file:line)

- `include/midigenesis/generators/math.h:66` `StrategyInput` has form, ctx, role, span, range, params; no other-role
  events. `math.h:76` `StrategyFn(const StrategyInput&, RandomStream&)`.
- `src/generators/math_engines.cpp:96` `GeneratorRegistry::run` takes `StrategyInput` **by value**, validates params,
  runs on substream `id`, then clips to span, folds octaves and sorts (lines 107-121).
- `src/generators/bass_interaction.cpp:260` `guideLead` builds a synthetic lead; `:282` `contraryBass` uses pitch
  direction of a pitched lead; `:293` `bi_contrary_to_lead` = `contraryBass(guideLead(in))`. Ids registered: 
  `bi_syncopated_anticipation`, `bi_chromatic_walk`, `bi_delayed_root`, `bi_pedal_to_walking`, `bi_call_response`,
  `bi_contrary_to_lead`. None reads drum onsets. Do not feed drum pitches into `contraryBass`.
- `src/generators/rhythm_arrangement.cpp:121-160` style-fixed kick/snare/hat step patterns (kick per style at
  :126-147). `:37-41` groove templates (`straight`, `swing_8th`, `swing_16th`, `mpc_58` ...). `:54` `applyGroove`,
  `:86` `additiveMeter` (e.g. {2,2,3}), `:464` `orchestrate` (octave-fold into lane, then a per-beat **density budget
  that removes the lowest-velocity unlocked notes**), `:661` `humanize` (timing offset clamped to `maxOffsetTicks`,
  never reorders).
- `src/generators/song.cpp:231` role loop: each role generated per section, independently, through `runWithFallback`;
  velocity scaled by section energy (`:275`); theme recurrence on the lead track; then `orchestrate` (`:305`), the
  MG-251 arrangement filter, then groove for all tracks and humanize for **non-drum** tracks (`:323-336`).
- `src/generators/genre_profiles.cpp:349-353` `pop` roles are already ordered Drums, Bass, Piano, Pad, Lead, groove
  `straight` 0.0, humanize {timing 0.3, velocity 0.4, gate 0.2, maxOffsetTicks 10, phraseArc 0.5}. So in pop the drums
  are generated first today, but the bass never sees them, and humanize can move bass onsets up to 10 ticks off the
  unhumanized kick. `orchestrate` can also delete a bass note that sat on a kick.
- `include/midigenesis/generators/expression_generation.h:19-32` six `ex_*` strategies (phrase crescendo, cadence
  ritardando, articulation contrast, accent shaping, rubato compensation, ensemble timing) that keep pitches, order,
  count and span; `metricWeight` at `:25`. `generators.h:92-96` `GrooveTemplate`/`applyGroove`, `:161-162`
  `HumanizeOptions`/`humanize`, `:99` `additiveMeter`. Reuse these for slice 2; no new expression engine.
- `src/orchestration/variant_jobs.cpp:332-347` copies the base score for alternatives (jobs can run off the UI
  thread), so any guide must be owned data, not a view into a live track.

## 3. Proposed design

### 3.1 The guide type (mg_core, Qt-free)

```cpp
namespace mg::gen {
struct GuideOnset { Tick at; int accent; };          // accent 1..127 (source velocity); at in score ticks
struct RhythmGuide {
    int version = 1;
    TrackRole source = TrackRole::Drums;
    std::vector<int> pitches;                         // explicit source mapping, e.g. GM {35, 36} for kick
    Tick spanStart = 0, spanEnd = 0;                  // half-open [spanStart, spanEnd), canonical score ticks
    std::vector<GuideOnset> onsets;                   // sorted, unique `at`, all inside the span, at most 4096
};
// Builds a guide from finished notes of the source track; errors guide.bad_span, guide.too_many, guide.empty_mapping.
Result<RhythmGuide> makeRhythmGuide(const std::vector<Note>& source, TrackRole role, std::vector<int> pitches,
                                    Tick spanStart, Tick spanEnd);
}
```

Owned value, bounded size, no pointers, lifetime = the synchronous `run` call that copies it.

### 3.2 Seam choice: two candidates, decided after the caller audit (task 1 of the feature)

A. **Optional field on StrategyInput**: `std::optional<RhythmGuide> guide;` Default empty. Only new opted-in strategies
read it. Cost: changes a widely copied struct (ABI only inside the repo; all callers rebuild). Every existing strategy
ignores it, so outputs stay identical; the proof is the catalog fingerprint goldens plus a test that runs all 292
strategies with and without an unrelated guide and compares digests.

B. **Composition-level adapter**: no StrategyInput change. A new function
`Result<std::vector<Note>> coordinatedBass(const StrategyInput&, const RhythmGuide&, RandomStream&)` in
`bass_interaction.cpp`, called only by `composeSong` when the request is coordinated. Cost: the operation is not
reachable through `GeneratorRegistry::run`, so `generator.run`, MGL ENGINE and F46's registry adapter cannot use it.

**Recommended default: A.** It keeps one operation interface for baseline and candidate (plan §5.1 point 2), lets F46
run the new strategy through the existing registry adapter, and lets regional regeneration (F15) pass a guide later.
B stays the fallback if the audit shows a caller that serializes `StrategyInput` byte for byte (none found in this
read; preview manifests serialize params, not the struct; confirm in the audit).

### 3.3 New strategy and composeSong opt-in

- New strategy `bi_kick_lock` v1 (name to confirm in spec), role Bass, params: `share` (0..1, fraction of kick onsets
  that get a bass onset, default 1), `offbeat` (0..1, complementary offbeat fill, default 0.25). Pitch selection reuses
  the existing chord-tone choice (`bass_root_fifth` logic) at each chosen onset; no new harmony code.
- Without a guide: `bass_interaction.no_guide`. In `composeSong` that goes through the existing announced fallback chain
  (MG-636), so it is never silent.
- `ComposeRequest` gains `bool coordinated = false;` (or the F19 recipe sets it). Only when true: after the Drums
  track's sections are generated, `composeSong` builds one guide per section from the drums notes (kick pitches 35/36)
  and passes it to the Bass role's input. When false, the code path is the current one: same role order, same
  substream names, same errors. Role order is not changed; a coordinated request whose Drums role is not before Bass is
  refused (`song.guide_order`), never silently reordered.

### 3.4 Keeping the relationship to the final events

Final-event rule, checked on the composed output, not on the guide:
- Humanize: in coordinated mode a bass note whose pre-humanize onset equals a guide onset keeps the kick's final onset
  (drums are not humanized, so this means: skip the timing offset for those bass notes; velocity and gate humanize still
  apply). Other bass notes humanize as now.
- Groove: drums and bass get the same template and amount already, so equal onsets stay equal; the check proves it.
- `orchestrate` density budget: in coordinated mode bass notes on guide onsets are protected from the density removal
  (treated like locked for that step only). Pitch folding still applies.
- Report line in `ComposeReport::notes`: "bass locked to N of M kick onsets" from the final events.

### 3.5 Slice 2 (expression, after slice 1 and pop listening)

Reuse `applyGroove` (AC01 swing), `ex_phrase_crescendo`/`ex_accent_shaping` (AC03 velocity curve, lead locked),
`ex_articulation_contrast` (AC04), and explicit `energy`/`density` params through ComposeRequest roleParams (AC05).
Only add code where an AC fails on actual output (e.g. a zero-velocity note-on detector belongs to F11's reader).

### 3.6 Slice 3 (after POP-06): AC06 7/8 2+2+3 through `additiveMeter` and a non-4/4 drum pattern; no 4/4 fallback.

## 4. File ownership

Owns: `include/midigenesis/generators/bass_interaction.h`, `src/generators/bass_interaction.cpp` (new strategy +
guide reader), new `include/midigenesis/generators/rhythm_guide.h` + `src/generators/rhythm_guide.cpp`,
`tests/core_standalone/rhythm_guide_check.cpp`, F18 fixtures.
Touches, one writer at a time: `include/midigenesis/generators/math.h` (one optional field; shared with every generator
group: needs PM ordering), `src/generators/song.cpp` (coordinated branch; F17 also edits it),
`src/generators/rhythm_arrangement.cpp` (orchestrate protection flag; F17 may edit), `include/midigenesis/generators/song.h`
(ComposeRequest flag). Does not touch edit.cpp (F14) or recipes.cpp (F19; the recipe only sets the flag).

## 5. Predecessors

F06 baseline of current pop output (the "current" arm), F07-F10 refactor seams for the touched files, F13 seam for the
location-specific diagnostics (displaced accent, AC02 negative), F19 initial interface (`coordinated` flag), F46
KIT-01..03 for the paired DEV-X1 run, F11 independent SMF reader for final-event checks.

## 6. Independent oracle and tests

- Unused-guide parity: all existing strategies, fixed seeds, same version: catalog fingerprints and `composeSong`
  digests for every profile unchanged (pin metadata/serialization as the plan asks).
- Hand tick tables at 480 PPQ: a planted guide with one onset moved by one sixteenth (120 ticks) changes only the bass
  onsets in that beat window (local, not a global shift). Empty guide, onset at spanEnd (half-open: excluded), negative
  tick, unsorted input, >4096 onsets, missing kick mapping, repeated seed: each has an expected result or error code.
- Final timing: on composed pop output (coordinated, humanize on) every locked bass onset equals a final kick onset;
  orchestrate removed none of them; locked notes and accepted revisions unchanged.
- AC02 relationship computed by an independent reader over the SMF (F11), not by the generator's own helper.
- Paired DEV-X1 via F46: current pop vs coordinated recipe, same brief/seed/locks; owner listening or "not evaluated".

## 7. Risks

- Changing `StrategyInput` touches every generator build; mitigated by the default-empty field and full fingerprint test.
- Humanize/orchestrate exemptions change output only in coordinated mode; any leak into the default path is caught by
  the profile digests.
- "Locked to kicks" can sound stiff; that is a listening question for DEV-X1, not a claim.

## 8. Open questions (recommended default in bold)

- Q1 Seam: **A, optional owned field on StrategyInput**, confirm with the caller audit.
- Q2 Coordinated flag location: **`ComposeRequest::coordinated`, set by an F19 recipe**; no new CLI switch before POP-06.
- Q3 Humanize for locked bass notes: **no timing offset, velocity/gate humanize kept**. Alternative: copy the kick's
  offset (drums are not humanized today, so equal results).
- Q4 Strategy id: **`bi_kick_lock`** (new id, never re-using an existing one).
- Q5 Kick mapping: **GM 35 and 36 only**, explicit in the guide; other drum maps refused until tested.
