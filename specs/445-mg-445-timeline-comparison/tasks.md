# Tasks: MG-445 Timeline comparison

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/timeline-compare.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-445-timeline-comparison.md (S623 new; S510 also informs) and register S623 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.timeline_compare` (`timeline_compare_check: OK`) in tests/arrangement.cmake

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/arrange/timeline_compare.h per contracts/timeline-compare.md with a stub src/arrange/timeline_compare.cpp
- [X] T004 Write tests/core_standalone/timeline_compare_check.cpp: base 4-section song; after = section "c" moved before "b" with notes following (MG-437 commitSectionEdit), 3 lead notes changed in "d", 2 bass notes added, 1 removed, a new track, a removed track, a chord changed, a key change, a tempo change, a metre change; expected per-track counts, cells (label, bar range, counts), section changes ("moved bars a-b -> c-d"), chord/key/tempo/metre flags and text with "Before:" and "After:"; identical versions report identical; different lengths; workspace on MemoryWorkspaceStore: compareVersions(main, an alternative branch) and (revision id, main) give the same result as compareTimelines on the snapshots; unknown ref refused; all branch heads, history size and latest checkpoint unchanged
- [X] T005 [P] Write tests/gui/test_timeline_compare_panel.cpp: names; side-by-side labels "Before: main @ ..." and "After: <branch> @ ..."; keyboard zoom/scroll and scroll-bar moves on either view give equal viewports on both; overlay mode hides the before view and shows the strip; difference text; open song, undo depth, branch heads and history unchanged; legacy without file says unavailable, legacy with saved file compares file vs open song
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-445/red-phase.log

## Phase 3: User Story 1 - side by side, scrolled together (P1)

- [X] T007 [US1] Add `viewportChanged()` to ArrangementTimelineView (emitted from setView) and keep the scroll bar and accessible text in sync in setViewport, in src/gui/timeline_view.{h,cpp}; implement the side-by-side TimelineComparisonPanel with private read-only StudioDocument copies and two-way viewport synchronization in src/gui/timeline_compare_panel.{h,cpp}

## Phase 4: User Story 2 - overlay and differences (P1)

- [X] T008 [US2] Implement compareTimelines/readVersion/compareVersions in src/arrange/timeline_compare.cpp; ComparisonStrip (+/-/~ symbols and hatch, aligned to the after view) and the difference list in src/gui/timeline_compare_panel.cpp

## Phase 5: User Story 3 - nothing changes (P1)

- [X] T009 [US3] Ensure every panel path uses read snapshots only and never touches the studio document; capability-map rows in docs/round3/ux/capability-map.md

## Phase 6: Polish

- [X] T010 Release build -j 16; ctest -R "core.timeline_compare|test_timeline_compare_panel|test_timeline_view|core.timeline_|^ux\.|^docs\.|^research" -j 16; core-only build + targeted ctest; logs in .autonomy/evidence/MG-445/

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish; T005 parallel with T004.

## Implementation Strategy

MVP = US1 + US2. Optional real validation (owner walkthrough) is separate and not claimed.
