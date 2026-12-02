# Tasks: MG-603 First-run guided tour

**Input**: Design documents from `specs/603-mg-603-first-run-guided-tour/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/guided-tour.md, quickstart.md

**Tests**: Required (constitution V: test-first with a red-phase log).

## Phase 1: Setup

- [X] T001 Create .autonomy/evidence/MG-603/ with the source revision in revision.txt; read src/gui/start_screen.cpp, tests/gui/test_start_screen.cpp and the Help menu in src/gui/mainwindow.cpp

## Phase 2: Foundational (tests first, red)

- [X] T002 Write tests/core_standalone/shell_guided_tour_check.cpp: state codec (`not_seen`/empty → NotSeen; `declined`, `skipped`, `completed`; any other non-empty text → Declined; round trip), `shouldOfferTour` table (only NotSeen and not smoke), `stateAfterStartScreen` (NotSeen + not taken → Declined; other states unchanged; taken → unchanged), `stateAfterTour`, the 7 step ids in order with non-empty title/text/keys, ≤ 60 words each, distinct ids, `ref-` anchors, `tourPositionText`, `TourSession` navigation (back no-op at 0, next to last, next on last finishes); prints "shell_guided_tour_check: OK"
- [X] T003 Register `core.shell_guided_tour` and RUN_SERIAL/timeout for `test_guided_tour` in a new tests/round4_docs.cmake included from tests/CMakeLists.txt
- [X] T004 Write tests/gui/test_guided_tour.cpp (offscreen, Studio 2.0 shell, temp settings): fresh profile shows the start-screen offer with Compose with AI still focused; offer opens the tour at step 1 and closes the start screen; keyboard-only completion with Enter x7 (0 pointer events) stores completed; Escape at step 3 stores skipped; skip via Alt+S; Back disabled at step 1, Finish text at step 7, Back returns; closing the start screen without the offer stores declined; restart with each non-not-seen state shows no offer and no tour; smoke never offers; Help actionGuidedTour opens step 1 in any state and raises an existing tour; accessible names/descriptions on the window and every control; Tab order Back → Next → Skip; nothing in the studio changes (current workspace, document revision); no QNetworkAccessManager child created
- [X] T005 Add empty stubs (header with declarations, functions returning defaults) so the tests compile; build Release; run both tests and save the failing output to .autonomy/evidence/MG-603/red-phase.log

## Phase 3: User Story 1 + 4 - take the tour by keyboard (P1)

- [X] T006 [US1] Implement include/midigenesis/shell/guided_tour.h and src/shell/guided_tour.cpp (steps table, codec, rules, TourSession)
- [X] T007 [US1] Implement src/gui/guided_tour.h/.cpp GuidedTourDialog (non-modal, object names per contract, Back/Next-Finish/Skip with mnemonics, default Next, Escape = skipped, accessible names/descriptions, "Step N of 7: title" announced via accessible description and position label, token palette, focus return on close)

## Phase 4: User Story 2 - never repeats (P1)

- [X] T008 [US2] Store the state through a callback writing `ui/guidedTour/state` in the shell's user settings on every end of the tour; ignore write failures
- [X] T009 [US2] Start screen: "Start a short &tour" button (`startTour`) shown only when `shouldOfferTour(state, smoke)`; activating it closes the start screen without recording a start-screen choice and opens the tour; on any other close store `stateAfterStartScreen(state, false)` in src/gui/start_screen.cpp

## Phase 5: User Story 3 - Help restart (P1)

- [X] T010 [US3] Add `StudioShell::openGuidedTour()`, `guidedTour()` and the Help menu command `actionGuidedTour` "&Guided tour..." in src/gui/studio_shell.{h,cpp} (Studio 2.0 only)

## Phase 6: Polish

- [X] T011 Build Release (-j 6) /W4 /WX clean; run core.shell_guided_tour, test_guided_tour, test_start_screen and the UX inventory/IA checks (`governance.ia_catalogue`, `governance.ux_*` if registered) — add the new action and dialog to the catalogue only if the IA checker requires it; save logs
- [X] T012 Core-only Release build and `ctest --preset windows-msvc-core-release -R core.shell_guided_tour`; save log
- [X] T013 Commit the scoped feature

## Dependencies

T001 → T002..T005 (red) → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013.

## Implementation strategy

Core rules first (testable in core-only), then the dialog, then the two hooks.

## Phase 7: Convergence

- [ ] T014 After merging main (MG-596/597 Studio pages and Panels tab), align the step keys and texts in src/shell/guided_tour.cpp with the real shell bindings (Panels tab key, Review page) and rerun core.shell_guided_tour, test_guided_tour and test_start_screen per FR-001 (partial)
