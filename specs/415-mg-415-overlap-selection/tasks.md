# Tasks: MG-415 Overlap selection

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/overlap-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S503 (WAI-ARIA APG Listbox pattern) for MG-415 (and add MG-415 to S505 informs) in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/overlap-selection.md (record the unretrievable Inkscape reference as not relied on); run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_overlap` (PASS `pianoroll_overlap_check: OK`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare PickEntry, GestureResult::Kind::Ambiguous + `picks`, `pitchName`, `describeCandidate` and the pick API in include/midigenesis/pianoroll/gesture.h with stubs in src/pianoroll/gesture.cpp
- [X] T004 Write tests/core_standalone/pianoroll_overlap_check.cpp and record the failing run in .autonomy/evidence/MG-415/red-phase.log

## Phase 3: User Story 1 - no guessed edits (P1)

- [X] T005 [US1] Tests: exact duplicate in one track and across tracks (multi scope): press -> Ambiguous with entries front first, move/release -> no edit; accept -> selection = entry, drag edits only it; a selected candidate bypasses the list; context/locked overlaps not ambiguous; additive pick toggles; stale pick refused; randomized >= 2,000 gestures on songs with forced duplicates: no edit targets a note outside the explicit selection; every ambiguous press opens a list
- [X] T006 [US1] Implement the ambiguity rule, pick state and accept/cancel/pickNote in src/pianoroll/gesture.cpp (closing on setScope/syncSelection)

## Phase 4: User Story 2 - keyboard (P1)

- [X] T007 [US2] Tests (core): cyclePick wraps both ways, pickFirst/pickLast, entry text "Note <id>, track <t>, C4 (60), ticks a-b, velocity v"; pitchName 0 -> "C-1", 60 -> "C4", 61 -> "C#4", 127 -> "G9"
- [X] T008 [US2] Implement the widget pick list (QListWidget "overlapPickList", accessible name "Overlapping notes", keys Down/Up/Tab/Shift+Tab/Home/End/Enter/Escape, item click, focus return, highlighted candidate outline) in src/gui/pianoroll_raster.h/.cpp
- [X] T009 [US2] Add tests/gui/test_layered_roll_overlap.cpp (keyboard-only: open at overlap, Down x3 wraps, Enter selects, Escape cancels; then drag moves only the picked note via StudioDocument; no song change from picking)

## Phase 5: User Story 3 - repeated click cycles (P2)

- [X] T010 [US3] Tests and implementation: press at the same pixel while picking advances the highlight (core + widget)

## Phase 6: Polish

- [X] T011 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll"; core-only build and ctest; save .autonomy/evidence/MG-415/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish.
