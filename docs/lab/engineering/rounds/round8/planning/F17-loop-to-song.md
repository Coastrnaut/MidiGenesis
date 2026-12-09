# R8F17 planning note: loop-to-song and coordinated arrangement

Status: static planning, no MG ids yet. Group G3, slot-5, branch round8/plan-g3-f19. Temporary note: folds into the
feature specs when ids exist, then deleted. Source: round8-master-plan.md §3.2 (energy_curve/motif_lane/section_edit/
templates/song/transition row), §3.3 POP-04, §5.1.1 DEV-X2, §6 R8F17, §6.2 F17 ACs. Code read at e2e2415c6.

## 1. Scope

Handle: "Reuse existing form/roles, section-specific development, intentional density/energy contrast, transition
fill/pickup, harmony/rhythm relationships, protect source motif. Support explicit meter and rests, long form/cancel.
Compare repeat-only/current/approved coordinated recipe with kit." Exit: actual full MIDI, independent timeline and
required roles, no truncation/lock change, distinct section behavior only if requested; full or predeclared-excerpt
listening.

Pop first (POP-04): a locked 8-bar source (hook + ensemble from POP-02) becomes the 80-bar form intro 8, verse 16,
build 8, chorus 16, break 8, return 16, outro 8 (153,600 ticks at 480 PPQ in 4/4). Odd meter (AC02) after POP-06.

## 2. Current-code facts (file:line)

Song generation (`src/generators/song.cpp`, `include/midigenesis/generators/song.h`):
- `song.cpp:123-127` one tempo and one meter at tick 0 (`TimeMap(480)`); `:130-148` form from preset, inline
  `label:bars`, MG-251 arrangement template, or explicit sections; `planSections` (`rhythm_arrangement.cpp:593`).
- `:173-206` harmony per section from the grammar with cadence by section type; `:208-211` one `Context` for all.
- `:213-229` one random theme (`makeMotif`) recurring in high-energy/chorus sections (`recurTheme`, `:284-300`).
- `:231-282` roles x sections run independently (`runWithFallback`, section energy -> params, velocity scale `:275`,
  `applyTension`), no source material input, no transitions, no cancellation.
- `:305` `orchestrate` (lane fold + density budget, `rhythm_arrangement.cpp:464`); `:306-320` MG-251 per-section role
  filter (`templateSectionHasRole`) = intended dropouts; `:323-336` groove, humanize, clamp to song end.
- `song.h:50-65` `ComposeRequest` has no source-material field.

Arrangement modules (`src/arrange/`, mg_core):
- `include/midigenesis/arrange/templates.h:6-12, 80-98` `adaptToTemplate`: re-arranges the song's **own** material into
  template sections by repeating source bars; **items crossing a section end are shortened**; refuses changed locks
  (`src/arrange/templates.cpp:464` `template.locked`) and varying meter (`template.meter_varies`). This is the natural
  **repeat-only baseline** (AC06), with its truncation rule to keep visible, not to copy.
- `include/midigenesis/arrange/template_alternative.h:2-33` stores an adaptation as a draft Alternative branch, refusals
  before anything is stored.
- `include/midigenesis/arrange/section_edit.h:2-15` move/duplicate/resize/split with preview + `section.stale_preview`.
- `include/midigenesis/arrange/energy_curve.h:2-55` intended vs measured energy; `requestEnergyGeneration` only describes
  a request.
- `include/midigenesis/arrange/motif_lane.h` exact motif relations (F16 uses it).
- `include/midigenesis/arrange/register_planner.h` whole-mix register plan (F18/F17 reuse).
- `include/midigenesis/generators/arrangement_templates.h:12-48` `TemplateSection {label, type, bars, energy, roles}`,
  `ArrangementTemplate {meter, tempo, minutes window, sections}`, `templateSectionHasRole`.
- Transitions: MG-249 strategies `tr_dropout`, `tr_drum_fill`, `tr_energy_ramp`, `tr_motif_pickup`, `tr_pivot_bridge`,
  `tr_register_sweep`, `tr_rhythmic_thinning` (`src/generators/transition_generation.cpp`;
  `transition_generation.h:21-47` `windowStart`, `arrivalChord`, `boundaryTransitionRules`); MG-048
  `generateTransition` (`generators.h:150`) used by MCP `arrangement.transition` and `rhythm.fill`. `composeSong`
  never adds transitions. Drum fill flag `fillAtEnd` (`rhythm_arrangement.cpp:117`) is set only by MCP
  (`src/mcp/rhythm_tools.cpp:160`).
- Long form: `include/midigenesis/orchestration/full_song_workflow.h:2-73` (MG-375) staged 160-bar study over draft
  branches; `include/midigenesis/core/jobs.h:2-9` cooperative cancellation tokens in the job scheduler.

## 3. Proposed design

### 3.1 One operation: develop a source into a song (proposal only)

```cpp
namespace mg::arrange {
struct SongFromSourceSpec {
    Tick sourceStart, sourceEnd;               // half-open source region in the open song (whole bars)
    std::string form;                          // template id or "label:bars,..." (POP-04 default)
    std::map<std::string, std::vector<TrackRole>> sectionRoles;  // explicit dropouts; empty = template roles
    std::vector<std::string> hookSections;     // sections that state the source hook verbatim (default: chorus*)
    std::vector<std::string> answerSections;   // sections that state an F16-developed answer (default: verse*)
    bool transitions = true;                   // fills/pickups only at boundaries, from existing tr_* strategies
    std::uint64_t seed = 1;
    std::string recipe;                        // F19 recipe id@v for roles/strategies; empty = song's engines
};
struct SongFromSourceReport { std::vector<std::string> log; std::vector<SectionPlanLine> sections; int totalBars; };
Result<std::pair<Composition, SongFromSourceReport>> songFromSource(const Composition& base, const SongFromSourceSpec&,
                                                                    std::stop_token cancel = {});
}
```

- Pure function of the base snapshot; returns a new composition stored as a draft Alternative (reuse
  `template_alternative` storage) so nothing is accepted until the person promotes it (AC05 no accepted partial).
- Source material: copied verbatim (same ticks relative to the section start, same velocities/durations, motif tags
  kept, locks kept) into each hook section; never shortened (crossing notes at a section end are refused
  `song.source_crosses_section` unless the section is long enough, AC01 negative "no truncation").
- Answer sections: F16 `developMotif` (TransposedAnswer or RhythmVariation) on the lead; other roles generated per
  section with the recipe's strategies using the existing per-section loop (see 3.2), with section energy and roles.
- Dropouts: `sectionRoles` empties a role for a section exactly; re-entry at the next listed section (AC03).
- Transitions: at each boundary at most one existing `tr_*` strategy in the last 1-2 beats of the outgoing section,
  unlocked scope only, harmony from the chord map (AC04). No fill inside a hook section's locked material.
- Cancellation: checked between sections and before transitions; on cancel nothing is stored and the report says
  where it stopped (AC05).
- Rests and meter: explicit silent sections are allowed when declared; the meter comes from the source region; a form
  that needs another meter is refused `song.meter_mismatch` (no conversion, AC02 negative).

### 3.2 Avoid a second composer

Extract from `composeSong` the per-section role runner (`song.cpp:231-282`) into an internal function
`runRoleSections(const RoleSpec&, sections, ctx, params, rng)` with **byte-identical output** for composeSong (proved by
every profile's digest). `songFromSource` calls it for the non-source sections. No new harmony generator: chord map for
new sections comes from the existing grammar step (`:173-206`), also extracted unchanged; hook sections reuse the
source's chords.

### 3.3 Three arms for AC06 (F46)

`arrange_repeat_only@1` = `adaptToTemplate` (existing), `arrange_current@1` = `composeSong` with the same preset/form
and seed (current product), `arrange_from_source@1` = `songFromSource`. Same brief/seed/form, all attempts kept.

## 4. Seams needed

- **F14**: protected-note policy and proposal/accept/undo vocabulary (hook sections are protected scopes).
- **F16**: `developMotif` for answers; `figureFromNotes`.
- **F18**: coordinated bass for new sections when the recipe is coordinated (guide per section).
- **F19**: recipe -> roles/strategies (`recipeRequest` data, not composeSong call), `songForm` default.
- **F13**: timeline/role findings (required role missing, extra/truncated bars) used by AC01/AC03 diagnostics.
- **F46**: arms and paired run; **F20**: full-song audition; **F22**: export of the result (section clips).

## 5. File ownership and write order

Owns: new `include/midigenesis/arrange/song_from_source.h`, `src/arrange/song_from_source.cpp`,
`tests/core_standalone/song_from_source_check.cpp`, F17 fixtures, F46 arm registration.
Shared files, in order (one writer at a time, each merge before the next starts):
- `src/generators/song.cpp`: **F18 (coordinated branch, POP-02) -> F17 (extract role runner + harmony step, POP-04)**.
  F17's extraction must keep F18's coordinated branch inside the extracted runner.
- `include/midigenesis/generators/song.h`: **F18 (`coordinated` flag) -> F17** (no ComposeRequest change planned by F17).
- `src/generators/rhythm_arrangement.cpp`: **F18 (orchestrate protection flag) -> F17** (only if transitions need the
  drum `fillAtEnd` exposed; otherwise F17 does not touch it).
- `include/midigenesis/arrange/templates.h` / `src/arrange/templates.cpp`: **F17 only** (read, no behavior change; a
  report of shortened items for the baseline arm).
- `src/generators/edit.cpp`: not touched (F14/F15).

## 6. Independent oracle per AC (reviewer-written; own tick map and per-section role list, not product helpers)

- AC01: locked 8-bar hook source, 64-bar request intro 8/build 8/chorus 16/break 8/final 24. Oracle: hand tick map
  (1920 ticks/bar in 4/4 at 480 PPQ), total 122,880 ticks; every source event appears at each hook section start +
  offset, equal velocity/duration; each required role has >= 1 note per section where listed. Negatives: a repeat-only
  output (every section a copy) and a truncated last section are diagnosed by the F13 form finding.
- AC02 (after POP-06): 3/4 source, 3/4 form; oracle tick table (1440 ticks/bar), pickup policy fixture; 7/8 to 4/4 form
  -> `song.meter_mismatch`.
- AC03: drums absent in break: oracle per-section role list; zero drum notes in break ticks, drum notes in the bar after;
  planted missing drums in a chorus -> finding.
- AC04: fixed chords at a boundary, fill in last beat; oracle: every new transition note inside the outgoing section's
  last-beat window and unlocked; planted note one tick after the boundary -> caught by event diff.
- AC05: 3-5 minute form (e.g. 112 qpm, 112 bars = 4 min); oracle: finite note count bound (declared max), deterministic
  digest on rerun with the same version; cancel test: cancel after section 2 -> no stored branch, workspace hash equal.
- AC06: F46 manifest: three arms per unit, all attempts, no seed selection; listening packet or "not evaluated".

## 7. Risks

- Extraction from composeSong could shift RNG substreams: digest parity for all profiles before any F17 behavior.
- Hook copied too literally -> repeat-only feel: that is what AC06 measures, not something to tune blind.
- Shared-file collisions with F18: strict write order above.

## 8. Open questions (recommended default in bold)

- Q1 Where the operation lives: **`src/arrange/` (proposal producer)**, not inside composeSong.
- Q2 Result storage: **draft Alternative branch via template_alternative storage**; no direct main change.
- Q3 Default transitions: **one `tr_drum_fill` before chorus and `tr_motif_pickup` before return**, others opt-in.
- Q4 Odd meter: **after POP-06 only** (scope guard), refused cleanly before then.
