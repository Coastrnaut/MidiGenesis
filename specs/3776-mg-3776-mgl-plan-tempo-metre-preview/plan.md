# Implementation Plan: Plan view tells a tempo reset from an override, and shows metre conflicts before generation

**Branch**: `feat/g-studio-window-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`composer::buildPlanCard` (Qt-free, `src/composer/plan_card.cpp`) gains two structured lists and their sentences:

- `PlanCard::tempoChanges`: every tempo point after the first, with its bar, BPM and kind (`reset`, `override`,
  `unchanged`). The setting line describes a reset as "returning to the song tempo of 96 BPM at bar 17 (tempo reset)"
  and an override as "changing to 120 BPM at bar 9 (tempo override)".
- `PlanCard::metreConflicts`: one entry per arrangement cell (track x section, track order then section order) whose
  theme has its own METER and is regrouped in that section, found with the generator's own rule
  (`mgl::buildTimeline`, `mgl::compileArrangement`, `mgl::themeBars`, `mgl::themeMeter`). One line per conflict:
  "Metre conflict in section B: track LEAD plays theme T, written in 4/4, in 3/4 bars; generation will fit each written
  bar into one 3/4 bar."

The plan card is the view used for the accepted plan, the preview from the brief and the AI proposal at plan review
(`PlanCardPanel::showProposedPlan`), so the GUI needs no change: the lines appear in the card text. The MGL text and
every other line stay as they are.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free); Qt 6 Widgets for the acceptance tests only
**Primary Dependencies**: `include/midigenesis/composer/plan_card.h`, `src/composer/plan_card.cpp`; MGL timeline,
arrangement and theme-metre helpers (`midigenesis/mgl/timeline.h`, `arrangement.h`, `directives.h`)
**Storage**: none (the card is computed on demand)
**Testing**: new `tests/gui/test_plan_tempo_metre.cpp` (tests/gui glob into mg_studio_tests), registered in
`tests/qt/CMakeLists.txt` as `gui.plan.tempo_reset_vs_override` (slot `tempoResetVsOverride`) and
`gui.plan_preview.metre_conflict_before_generation` (slot `metreConflictBeforeGeneration`), offscreen, timeout 300.
Both are new Qt tests the gate's core filter drops: one row each in
`tests/governance/gate_core_step/core-step-dropped-tests.tsv`.
**Target Platform**: Windows x64 (Linux, macOS development builds)
**Constraints**: mg_core stays Qt-free; no MGL or project format change; no provider contact (scripted mock only).

## Constitution Check

- II Local-first, deterministic core: pure functions of the plan document; no network. Pass.
- IV Verified MIDI correctness: generation is unchanged; the conflict rule is the generator's own (`themeBars`). Pass.
- V Proportionate verification: two offscreen acceptance tests with planted plans and planted negatives. Pass.
- VI Honest quality: the card states what generation will do, not a quality judgement. Pass.

## Project Structure

```text
include/midigenesis/composer/plan_card.h   # PlanCardTempoChange, PlanCardMetreConflict, the two lists
src/composer/plan_card.cpp                 # computing them and their lines
tests/gui/test_plan_tempo_metre.cpp        # the two acceptance slots
tests/qt/CMakeLists.txt                    # registrations
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # two rows
```

## Complexity Tracking

None. Post-design re-check: unchanged, all pass.
