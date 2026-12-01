# Tasks: MG-531 Accessible arrangement

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/accessible-arrangement.md, quickstart.md
**Tests**: requested (test-first). A red-phase log is recorded before implementation.

## Phase 1: Setup

- [X] T001 Record the source revision and the baseline (pointer actions without keyboard equivalents: marker click range, Ctrl+click lanes, bar click, Shift+click without a pointer anchor) in .autonomy/evidence/MG-531/README.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/accessible_arrangement_check.cpp: parity table ids unique and covering marker.click, lane.click, lane.ctrl_click, bar.click, bar.shift_click, overview.click, wheel, ctrl_wheel, tooltip, escape; cellStatusText for every cell of a 3-track x 3-section fixture against a buildAgentOverlay overlay (proposal cell, candidate cell, stale item, empty cell, no overlay, no section, unknown track); arrangementListing contains every track, section and unscoped item; keyboardStartBar rule and clamping. Register core.accessible_arrangement in tests/arrangement.cmake
- [X] T003 [P] Write tests/gui/test_accessible_arrangement.cpp: parity of each pointer action against its keys on two ArrangementTimelineView instances over one StudioDocument (focused marker, active/selected tracks, range begin/end/tracks, viewport, signal counts); no-section and no-track songs; status text with an overlay; Ctrl+L listing; AgentOverlayPanel keyboard cell change lists the same ids as selectCell and cells speak cellStatusText; keyboard.md table equals timelineKeyEquivalents(); Tab moves focus out of the view (no trap); for the overview click and the wheel the compared end state is "the clicked tick is visible and follow is suspended" (analyze C1)
- [X] T004 Build both before accessible_arrangement.h exists; save .autonomy/evidence/MG-531/red-phase-build.log

## Phase 3: User Story 1 - Keyboard parity (P1)

- [X] T005 [US1] Implement timelineKeyEquivalents and keyboardStartBar in include/midigenesis/arrange/accessible_arrangement.h and src/arrange/accessible_arrangement.cpp (add to the mg_core source list)
- [X] T006 [US1] Add Enter/Space section range, Ctrl+Up/Down additive lanes, Ctrl+Left/Right bar cursor, Shift+Left/Right without a pointer anchor and last-bar clamping, keyEquivalents() in src/gui/timeline_view.h and src/gui/timeline_view.cpp

## Phase 4: User Story 2 - Textual task status (P1)

- [X] T007 [US2] Implement cellStatusText and arrangementListing in src/arrange/accessible_arrangement.cpp
- [X] T008 [US2] Add setAgentOverlay, cell status in statusText, Ctrl+L listing mode and listingText() in src/gui/timeline_view.h/.cpp
- [X] T009 [US2] Agent overlay panel: cell AccessibleTextRole = cellStatusText, arrangementListing() and the grid's accessible description in src/gui/agent_overlay_panel.h/.cpp

## Phase 5: User Story 3 - Reference stays true (P2)

- [X] T010 [US3] Add "Arrangement timeline keys (MG-531)" to docs/round3/ux/keyboard.md, matching the parity table; capability-map rows in docs/round3/ux/capability-map.md

## Phase 6: Polish

- [X] T011 [P] Sources S691, S692 in docs/research/sources.json and docs/research/source-register.md; docs/round3/research/mg-531-accessible-arrangement.md; rows in docs/round3/research/research-review.md; run research_check
- [X] T012 Release build, targeted ctest (accessible_arrangement, timeline_view, agent_overlay, keyboard_action_map, focus_traversal, accessible_naming, ux.*, docs.*, governance.*), Qt-free core build and core.accessible_arrangement; logs to .autonomy/evidence/MG-531/; regenerate the UX inventory if it changed

## Optional real validation (owner)

- Narrator walkthrough of the timeline with these keys (MG-540); not automated and not claimed.

## Dependencies

T002-T004 before T005; T005 before T006; T007 before T008/T009; T010 after T006; T012 last.

## Phase 7: Convergence

- [X] T013 Drive every new timeline key (Enter, Ctrl+arrows, Shift+arrows, Ctrl+L) on a song whose timeline build fails (duplicate track ids) and assert a safe no-op with the "Timeline unavailable" status in tests/gui/test_accessible_arrangement.cpp per spec Edge Cases (partial)
