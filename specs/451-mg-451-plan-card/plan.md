# Implementation Plan: MG-451 Plan card

**Branch**: `451-mg-451-plan-card` (worktree branch `worktree-agent-a7f26377967751399`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/composer/plan_card.h` / `src/composer/plan_card.cpp`: `buildPlanCard()` reads an
`mgl::Document` and produces sections (with chords per bar from the section's harmony, repeat groups unrolled, 64 bars
listed), themes, tracks, key, tempos, meters, the estimated duration (`estimatePlanSeconds`, meter and tempo in force per
bar) and plain-language lines; `advancedText` is `mgl::formatText(plan)`; `advancedMatches()` re-parses it and requires
`mgl::sameAst` plus equal `mgl::dumpCanonical`. Sources: `planCardForSong()` (branch head envelope: attached plan =
accepted, detached = reference with reason, none = nullopt) and `planCardFromBrief()` (MG-447 brief -> lead composer
`planComposition` offline, seed 1). Nothing writes. Qt `PlanCardPanel` (undocked, `src/gui/plan_card_panel.*`): shows
the card text, source line, "Preview plan from brief" (from a BriefPanel), "Show stored plan", an "Advanced" toggle with
a read-only MGL view.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MGL AST, formatter, parser, `sameAst`, `dumpCanonical` (MG-147..MG-162); envelope plan state
(MG-320); lead composer `planComposition` (MG-203); MG-447 `toCompositionBrief`.

**Storage**: none (read-only).

**Testing**: `core.composer_plan_card` (Qt-free): hand-built fixture plan (6 sections, 2 harmonies one with a repeat
group, 1 theme with transforms, 5 tracks, tempo change at bar 9, meter 3/4 from bar 13) with an independent duration
oracle and per-section chord oracle; lists equal plan elements in order; advanced text round trip for the fixture, the
MGL example documents (`mgl/examples.h`) and lead composer plans for every genre preset with three durations; no-section
plan -> no duration; detached plan via the workspace -> source detached with reason; plan state none -> nullopt;
workspace fingerprint (head token, checkpoint, event count, drafts, history) unchanged after planCardForSong and
planCardFromBrief; planner refusal surfaced (unknown genre is impossible after brief validation, so an imitation brief
gives composer.brief.artist_reference; an invalid brief gives composer.brief.*). `test_plan_card_panel` (Qt offscreen):
names; stored plan shown with its source; preview from brief shows the preview source; Advanced view read-only and its
text equals formatText of the shown plan; revision token, checkpoint view and transport counters unchanged.

**Constraints**: read-only; Qt-free core; no network.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass. |
| II Qt-free offline core | Pass. |
| III Modular | Pass: reuses MGL formatter/parser and lead composer; no second plan representation. |
| VI Honest quality | Pass: duration labelled an estimate; no musical-quality claims. |
| VII Provenance | Pass: S806/S807 registered. |
| Studio 2.0 | Pass: human control - the plan is shown before anything is accepted; no auto mutation. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/composer/plan_card.h, src/composer/plan_card.cpp
src/gui/plan_card_panel.{h,cpp}
tests/core_standalone/composer_plan_card_check.cpp, tests/composer.cmake, tests/gui/test_plan_card_panel.cpp
docs/round3/research/mg-451-plan-card.md, sources S806, S807
```

## Thread and transaction boundaries

UI thread; planCardForSong uses one read snapshot through the service; the preview is a pure computation.

## Complexity Tracking

No violations.
