# Implementation Plan: Audition panels: duplicates, difference, stop and refusal journey

**Branch**: `round8/mg-1072-1103-variants` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1073-mg-1073-audition-panels-duplicates-difference-stop/spec.md`

## Summary

Show MG-1072's duplicate marks, distinct counts and factual differences in the variant generation panel (new
"Duplicate" and "Difference" columns, a summary line), and a "same notes as" phrase in the candidate decisions rows and
the compare dock status; give the A/B controller a start bar (MG-1072 aligned plan), a release-on-switch, a Stop with
all-notes-off and a Cancel that unloads the pair; add the Start-at-bar, Stop and Cancel controls to the A/B panel and an
"A = base / A = another candidate" choice to the compare dock; and add a host-set provider state to the variant panel
that disables generation with the reason, never calls the generator, and offers an explicit "Use the offline engine
instead" action. Tests extend the existing Qt tests with recording stubs (mock MIDI port log, transport state) and a
counting mock generator.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (mg_gui), offscreen Qt tests
**Primary Dependencies**: MG-1072 (`VariantResult::distinctKey/distinctAs`, `VariantJobView::distinctGroups/
distinctCount/unknownKeys`, `VariantJobService::difference`, `orch::distinctKey`, `exporter::planAlignedAudition/
planAlignedSwitch/planAlignedStop`), MG-500/501 A/B controller and panel, MG-512 TransportService (owner
candidate_audition), MidiOutputService (`stop()` = safe reset: note-offs and all-notes-off) with `MockMidiPort::Log`,
MG-457 variant panel, MG-507..510 decisions panel, MG-497 browser via the compare dock
**Storage**: none new (reads stored variant results and candidates only)
**Testing**: `test_variant_generation_panel` (US1 duplicate/difference/summary; US3 refusal journey with a counting
mock generator), `test_ab_audition` (US2 start bar, switch releases, stop all-notes-off, cancel clears; compare dock
side-A choice), `test_candidate_decisions_panel` (duplicate phrase); all offscreen with a timeout, RUN_SERIAL as today
**Target Platform**: Windows x64 of record
**Project Type**: desktop GUI (Qt Widgets) over Qt-free core
**Constraints**: no Qt in mg_core; no provider or network in tests; the panels never write the accepted song; existing
mnemonics and Ctrl+T unchanged; text states for every new cue (no colour-only); X06 transport-spy assertion is
MG-1078's
**Scale/Scope**: about 300 lines product, about 350 lines test

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Offline, no silent fallback | Pass: provider refusal disables generation; offline only by the person's explicit action, announced. |
| III Safe optional integrations | Pass: the panel never queries or retries a provider; the host supplies the state. |
| V Test-first | Pass: test cases written before the panel code. |
| VI No fabricated listening | Pass: difference text is counts and bars; no rating. |
| Studio 2.0 accessibility | Pass: labelled controls with mnemonics, Escape for cancel, state in words. |
| Single mutable score | Pass: no workspace write in audition, stop, cancel or display. |

Post-design re-check: Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1073-mg-1073-audition-panels-duplicates-difference-stop/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/panels.md
└── tasks.md
```

### Source Code

```text
src/gui/ab_audition_controller.{h,cpp}     # setStartBar, startBar, cancel, releases on switch, stop all-notes-off, lastReleaseCount
src/gui/ab_audition_panel.{h,cpp}          # Start at bar, Stop, Cancel preview (+Escape), state words
src/gui/compare_dock.{h,cpp}               # side A choice (base or another candidate of the task), "same notes as" status
src/gui/candidate_decisions_panel.{h,cpp}  # "same notes as <candidate>" in row text
src/gui/variant_generation_panel.{h,cpp}   # Duplicate + Difference columns, summary, provider state, offline action
tests/gui/test_ab_audition.cpp, tests/gui/test_variant_generation_panel.cpp, tests/gui/test_candidate_decisions_panel.cpp
```

**Structure Decision**: the five listed GUI files and their existing tests; no new target.

## Design notes

1. **Controller start bar**: `setStartBar(int bar)` builds `planAlignedAudition({&pair.a, &pair.b}, bar)`; refusal keeps
   the old bar and returns the error. `play()` from a stopped state seeks the active side to its `originSeconds`.
2. **Switch**: before the existing boundary stop, `planAlignedSwitch` gives the releases; for the external MIDI output
   the existing `midi_->stop()` already sends note-offs and all-notes-off for every sounding note (safe reset); for the
   in-app transport the transport stop ends every voice. `lastReleaseCount()` = the plan's release size (shown in words).
   Switching to the active side is a no-op.
3. **Stop**: `planAlignedStop` result; external MIDI `stop()` (safe reset); transport stop; position = origin of the
   active side; state "stopped".
4. **Cancel**: Stop, then `pair_.reset()`, state "cleared"; `play()`/`switchTo()` return `ab.not_loaded` ("nothing
   loaded").
5. **Variant panel columns**: table columns become variant, seed, state, candidate, duplicate, difference (rowText
   columns 4 and 5); summary from `distinctCount()`/`stored()`/`unknownKeys()`; difference from
   `VariantJobService::difference` as "+A -R ~M notes, bars F-T".
6. **Provider state**: `enum class ProviderState { Available, Unavailable, ConsentDenied }`,
   `setProviderState(state, reason)`; `generationAllowed()` = not read-only and (native or Available); Generate,
   Continue disabled otherwise; `generate()`/`continueJob()` return false before any job record; the status text names
   the reason; "Use the offline engine instead" (`&Use offline engine`, Alt+U) calls `setEngine(native, ...)` and sets
   the status "Switched to the offline native engine by your choice".
7. **Decisions panel and dock duplicates**: among candidates of the same task with the same base revision, equal
   `orch::distinctKey` of the candidate versions (whole song, StableId) → "same notes as <earliest candidate short
   hash>" appended to the row text / dock status.

## Complexity Tracking

None.
