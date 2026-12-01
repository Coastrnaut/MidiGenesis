# Tasks: MG-435 Section range selection

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/range-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/section-range-selection.md (S510, S513 registered for MG-435); run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.timeline_range` (`timeline_range_check: OK`) in tests/timeline.cmake

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/timeline/range.h per contracts/range-contract.md; add range()/setRange()/clearRange() to include/midigenesis/timeline/selection.h and `range`/`rangeText` to TimelineFrame in include/midigenesis/timeline/render.h
- [X] T004 Write tests/core_standalone/timeline_range_check.cpp: brute-force oracle (ticks = barToTick, "0 <= begin < end <= roll::kMaxTick", firstBar/endBar per data-model, notes = valid notes on scoped tracks with begin <= start < end sorted, heldOver = start < begin < end(), locked = note or track lock, sections intersecting) on a fixed variable-meter song and >= 200 randomized songs with random bar/tick/section ranges and random track subsets; extendBars symmetry; barAtColumn = bar of firstTickAtX; refusals (timeline.range_empty, timeline.range_bounds, timeline.unknown_track, timeline.unknown_section, timeline.timeline_stale); validateScope stale after note edit / track removal / section change and ok on the same song; remapScope equals a fresh selection and drops removed tracks (unknown_track when none left); scopeJson canonical, deterministic, fields per data-model "Scope document", contains no track names; scopeText examples; SharedSelection setRange equal -> no notify, clearRange notifies once; draw list scope band (Selection layer) x = x(begin) + headerWidth, width max(1, x(end) - x(begin)), covering the marker row and scoped lanes only; song byte-identical
- [X] T005 [P] Extend tests/gui/test_timeline_view.cpp: marker click sets a section scope (all tracks) in the shared selection; lane click + shift-click gives the same scope as selectBars for that track; Shift+Right twice extends by two bars; Escape clears (one notification); statusText/accessibleDescription show the scope text; rangeSelected emitted; song unchanged
- [X] T006 Stub src/timeline/range.cpp and the selection range methods; record the failing run in .autonomy/evidence/MG-435/red-phase.log

## Phase 3: User Story 1 - exact scope (P1)

- [X] T007 [US1] Implement selectTicks/selectBars/selectSectionRange, extendBars, barAtColumn, rangeBand, scopeText in src/timeline/range.cpp (one pass over scoped tracks' notes; validity like MG-432)
- [X] T008 [US1] Draw the scope band and text in src/timeline/render.cpp (translucent focus fill + Thick outline over the marker row and scoped lanes; text in the marker-row header cell)

## Phase 4: User Story 2 - use for edits and AI instructions (P1)

- [X] T009 [US2] Implement validateScope, remapScope, scopeJson (kind "mg.timelineScope", version 1) in src/timeline/range.cpp; SharedSelection::setRange/clearRange in src/timeline/selection.cpp

## Phase 5: User Story 3 - no dragging needed (P2)

- [X] T010 [US3] Extend ArrangementTimelineView in src/gui/timeline_view.{h,cpp}: marker click -> section scope; lane canvas click -> bar scope (anchor) for the lane track; shift-click -> extendBars(anchor, bar); Shift+Left/Right -> move focus bar and extend; Escape -> clearRange; rangeSelected signal; remap the shared range on document change (clear when refused); scope text in statusText/accessible description

## Phase 6: Polish

- [X] T011 Release build -j 16; ctest -R "core\.timeline_|test_timeline_view" -j 16; core-only build + ctest; save .autonomy/evidence/MG-435/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish; T005 parallel with T004.

## Implementation Strategy

MVP = US1 + US2 (exact, verifiable scopes); US3 completes pointer/keyboard parity in the view.

## Phase 7: Convergence

- [X] T012 Ctrl+click on a lane adds its track to the shared selection (additive); lane bar ranges cover all selected tracks when the clicked lane is among several selected, in src/gui/timeline_view.cpp, with a view test, per spec Assumptions / FR-009 (partial)
- [X] T013 Add a section-edit case (move a section) to the staleness and remap checks in tests/core_standalone/timeline_range_check.cpp, per SC-003 (partial)
