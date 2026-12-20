# Tasks: Plan view tells a tempo reset from an override, and shows metre conflicts before generation (MG-3776)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/plan-card-lines.md](contracts/plan-card-lines.md)
**Tests**: requested by the acceptance criteria (two named offscreen tests).

## Phase 1: Setup

- [ ] T001 Add `PlanCardTempoChange` (bar, bpm, kind `reset` | `override` | `unchanged`) and `PlanCardMetreConflict` (section, startBar, bars, track, theme, themeMeter, sectionMeter) and the lists `PlanCard::tempoChanges`, `PlanCard::metreConflicts` in include/midigenesis/composer/plan_card.h

## Phase 2: User Story 1 - tempo reset vs override (P1)

**Goal**: the card labels each tempo change after the first as reset, override or unchanged, in words.
**Independent test**: `gui.plan.tempo_reset_vs_override`.

- [ ] T002 [US1] Compute `tempoChanges` in `composer::buildPlanCard` (song tempo = first tempo; equality at the card's printing precision) in src/composer/plan_card.cpp
- [ ] T003 [US1] Replace the setting line's "changing to" wording with the three contract phrasings in src/composer/plan_card.cpp
- [ ] T004 [P] [US1] Write slot `tempoResetVsOverride` (plan 96 -> 120 at bar 9 -> 96 at bar 17: override at 9, reset at 17, labels differ; single tempo lists none; 96 -> 120 -> 110 gives two overrides) through `PlanCardPanel::showProposedPlan` in tests/gui/test_plan_tempo_metre.cpp

## Phase 3: User Story 2 - metre conflict in the preview (P1)

**Goal**: the card names each place generation will regroup a theme written in another metre, before generation.
**Independent test**: `gui.plan_preview.metre_conflict_before_generation`.

- [ ] T005 [US2] Compute `metreConflicts` with `mgl::buildTimeline`, `mgl::compileArrangement`, `mgl::themeBars` and `mgl::themeMeter` (cells with a theme, not muted, track order then section order; none for an invalid plan) and add one line per conflict per the contract in src/composer/plan_card.cpp
- [ ] T006 [US2] Write slot `metreConflictBeforeGeneration`: card of a 4/4 THEME in a 3/4 section lists one conflict and its line; the same theme in 4/4 sections and a theme without METER list none; the studio window's AI flow at plan review (scripted mock provider) shows the line on the plan card while the song has no notes, in tests/gui/test_plan_tempo_metre.cpp

## Phase 4: Polish

- [ ] T007 Register `gui.plan.tempo_reset_vs_override` and `gui.plan_preview.metre_conflict_before_generation` (offscreen, RESOURCE_LOCK qt-offscreen, timeout 300) in tests/qt/CMakeLists.txt (no row in tests/governance/gate_core_step/core-step-dropped-tests.tsv: Qt tests are not registered in the core build, so the core filter drops nothing)
- [ ] T008 Build mg_studio_tests and run both tests plus the plan card tests (`test_plan_card_panel`, `core.ai_song_flow`) after the final `git merge main`

## Dependencies

T001 -> T002/T005; T002 -> T003; T004 needs T003; T006 needs T005; T007 needs T004/T006; T008 last. US1 and US2 are
independent after T001.

## Implementation strategy

US1 first (smallest), then US2; one build and one test run for both.
