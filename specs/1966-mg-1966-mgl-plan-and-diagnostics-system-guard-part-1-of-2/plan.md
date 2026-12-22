# Implementation Plan: MGL plan guards — silent spans, precondition parity, brief pre-check, phrase-end report (MG-1966)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2/spec.md`

## Summary

Four additive changes, all in the Qt-free core plus one CLI command:

1. **Silent span** (AC-1): a new hint flag `song.silent_span` in `mgl::songFlags` (src/mgl/song_flags.cpp), computed
   from note onsets over aligned 8-bar groups of the composition's bar map (`Composition::timeMap`, `totalBars()`).
2. **Precondition parity** (AC-3): a test that runs `mgl::checkPlan` plus `lintPlan(..., {engineCells=true})` and then
   `mgl::compile` with seeds 1-4 (engine fallback off) on a fixed manifest; any gap is closed in src/mgl/lint.cpp.
3. **Brief pre-check** (AC-4): `mgl::checkPlanAgainstBrief` (src/mgl/semantic.cpp, MG-1959) gains a second overload
   taking the stated key, tempo and metre; `mgl validate --brief` (src/cli/mgl_cli.cpp `cmdValidate`, reader
   `mg::cli::briefGenre` in src/cli/brief_options.cpp) passes them. In the AI flow, src/orchestration/llm_song_plan.cpp
   adds `kDivergenceKey` beside `kDivergenceTempo`/`kDivergenceMeter` (research item 11b, MG-674), so the brief's key is
   kept unless accepted (`acceptPlanValueFields()` gains `key`).
4. **Phrase-end report** (AC-5): new `mgl::phraseEnds(const Document&, const Composition&)` in a new
   src/mgl/phrase_ends.cpp with include/midigenesis/mgl/phrase_ends.h, using `resolveMotifs` (src/mgl/motif.cpp) for
   phrase lengths, `SectionOverride::theme`/`TrackStmt::theme` for placements and `Composition::chords` (`ChordEvent`
   root, roman) for the arrival; CLI `midigenesis mgl phrase-ends PLAN [--json]` in src/cli/mgl_cli.cpp.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux/macOS CI)

**Primary Dependencies**: mg_core only (mgl, orchestration, ai readers); no Qt in any new code

**Storage**: none new; stored song flags are read through `songFlagsFromJson` (unknown codes already tolerated);
stored plan results gain a `key` divergence only for new plans

**Testing**: CTest through `mg_core_tests` check programs (tests/mgl/CMakeLists.txt pattern of `plan_honesty_check`),
plus one CLI test through the `mg_mgl_cli` helper

**Target Platform**: Windows x64 (record), Linux and macOS dev

**Project Type**: library + CLI

**Performance Goals**: silent-span and phrase-end passes linear in notes; parity corpus test under 300 s

**Constraints**: offline, deterministic, no provider calls (planted planner replies only), no metric registry row,
no CHART change, no grammar change

**Scale/Scope**: about 6 source files touched, 2 new files, 1 new check program, 5 tests

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only | pass |
| II Offline deterministic core | all new code in mg_core, no I/O, no network; CLI reads the plan file only | pass |
| III Modular engines / safe integrations | no provider path touched; the AI-flow change is a divergence, announced, never silent | pass |
| IV Verified MIDI correctness | compile output unchanged; flags and reports are read-only | pass |
| V Proportionate verification | one test per AC plus planted faults | pass |
| VI Honest quality | phrase-end report is a report, not a score; silent span is a hint, counts nothing | pass |
| VII Provenance | phrase-end definition cites GTTM and Caplin in its contract | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── silent-span.md
│   ├── brief-precheck.md
│   └── phrase-ends.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/song_flags.h      # kFlagSilentSpan
src/mgl/song_flags.cpp                    # addSilentSpans; songFlagsSchema text and maxItems (97 -> 129)
include/midigenesis/mgl/semantic.h        # checkPlanAgainstBrief overload with BriefValues
src/mgl/semantic.cpp                      # key, tempo, metre comparison
src/mgl/diagnostic_registry.cpp           # 6 new codes under kBrief
src/mgl/lint.cpp                          # only if the parity test finds a gap
include/midigenesis/orchestration/llm_song_plan.h  # kDivergenceKey
src/orchestration/llm_song_plan.cpp       # key divergence, adopt/uses, accept field
include/midigenesis/mgl/phrase_ends.h     # new
src/mgl/phrase_ends.cpp                   # new (picked up by the src/CMakeLists.txt glob; re-run the configure preset)
src/cli/brief_options.cpp                 # briefValues reader (key from prompt via ai::statedKeysInPrompt, tempo, meter)
src/cli/mgl_cli.cpp                       # validate --brief passes values; new subcommand phrase-ends
tests/mgl/guard_part1_check.cpp           # new check program, cases silent_span, precondition_parity, plan_brief_precheck, phrase_ends
tests/mgl/CMakeLists.txt                  # registration
tests/fixtures/mgl/mg1966/                # planted plans and the parity manifest
```

**Structure Decision**: Extend the existing MGL modules where each concern already lives (flags, brief check, plan
divergences); add one module for the phrase-end report because no existing module owns phrase placements.

## Design notes

- **Silent span**: bars come from the composition's bar map so meter changes count; a pickup is excluded as bar 0. The
  flag message: "bars 9-16: no note starts on any track". `countsApart=false`, `bar` = first bar. Bound 32 (+1 summary).
  Added in `songFlags` after `addEmptySections`; `song.no_notes` still returns early. Because `songFlagsSchema()` text
  changes (description and maxItems), the MCP tool-schema goldens and the interface index are regenerated in the same
  change (class mcp goldens through cmake/goldens_update.cmake); song outputs without a silent span stay byte-identical.
- **Parity**: manifest `tests/fixtures/mgl/mg1966/parity-manifest.txt` lists the guide examples (served by
  `mgl::modelReferenceLintClean` sources), the `.mgl` fixtures under tests/fixtures/mgl and planted limit plans built
  from tests/resources/generated/reference/catalog/engine-limits.md. A plan is "passed" when `checkPlan` is ok and the
  lint report has no error. Any compile error whose code is `mgl.compile.engine_failed` (or an engine refusal code
  carried by it) on seeds 1-4 fails the case and names plan, seed, track and section.
- **Brief pre-check (CLI)**: a struct `BriefValues {optional<KeySpec> key; optional<double> tempo; optional<pair<int,int>> metre; optional<string> genre;}`;
  the existing genre-only overload calls the new one, so MG-1959 output is unchanged. Key equality is by tonic pitch class
  and mode family (aeolian = minor, ionian = major). Codes: `mgl.sem.brief_key_mismatch`, `mgl.sem.brief_tempo_mismatch`,
  `mgl.sem.brief_metre_mismatch` (errors) and `mgl.sem.brief_no_key`, `mgl.sem.brief_no_tempo`, `mgl.sem.brief_no_metre`
  (notes, emitted only when the plan states that value and the brief does not). The notes are new output only for briefs
  given with `--brief`; existing goldens for `--brief` runs are checked and regenerated if they gain notes.
- **Brief pre-check (AI flow)**: in the proposal builder (llm_song_plan.cpp, beside the tempo/metre `compareValue`), when
  `base.brief.key` is stated and `doc.key` differs by the same equality, push `PlanDivergence{kDivergenceKey, brief, plan}`
  through `compareValue` (so MG-1280's nobody-chose rule applies when the key was not stated). The draft's key is never
  overwritten by the plan's key when the person stated one (today's `if (d.brief.key.empty() && doc.key)` already keeps it).
  `adoptPlanValue`, `usesPlanValue`, `planValueFits`, `divergenceText` and `acceptPlanValueFields` handle `key`. Stored
  results without a key divergence read as before (`divergencesFromJson` keeps unknown fields as data).
- **Phrase ends**: placements: each track section with `theme` naming a PHRASE (override first, then the track's own
  `theme` over its `sections`); the phrase repeats from the section start with period = resolved phrase length; each
  repetition end inside the section is a phrase end; sections with no phrase placement contribute their own end.
  `long_note`: on that track, last note with start < boundary; duration >= 1.25 beats (beat = the meter's denominator
  unit) and next note (start >= boundary) shorter or absent. `arrival`: the chord sounding at the boundary tick has
  root = key tonic, or (chord before boundary root = dominant of the key and chord at boundary root = tonic).
  JSON `mg.phrase_ends/1`: `{schema, ends:[{section, bar, beat, track, phrase, long_note:{value, reason}, arrival:{value, reason}}], sources:[...]}`.

## Planted faults (for tasks)

- F1: count onsets of held notes (any sounding note) instead of starts — a span with only a held note passes.
- F2: start spans at the pickup bar — the aligned span shifts and the planted 9-16 silence is not flagged.
- F3: the lint skips engine cells (engineCells false) in the parity path — a short-section plan passes and fails compile.
- F4: compare keys by text — "A aeolian" against "A minor" reports a mismatch.
- F5: the AI flow adopts the plan's key when the brief stated one — the generated song is in the plan's key.
- F6: `long_note` ignores the "next note shorter" clause — a run of half notes reports long_note true everywhere.

## Complexity Tracking

No violations. Proposed split recorded in the spec notes (AC-4 and AC-5 as their own ids) because the estimate is above
3 hours.
