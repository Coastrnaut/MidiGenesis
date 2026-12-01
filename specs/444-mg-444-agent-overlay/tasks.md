# Tasks: MG-444 Agent overlay

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/agent-overlay.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-444-agent-overlay.md (S622 new; S310 also informs) and register S622 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.agent_overlay` (`agent_overlay_check: OK`) in tests/arrangement.cmake

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/arrange/agent_overlay.h per contracts/agent-overlay.md with a stub src/arrange/agent_overlay.cpp
- [X] T004 Write tests/core_standalone/agent_overlay_check.cpp on MemoryWorkspaceStore: seed song (2 tracks, 3 sections, chords); candidate A via ws::saveCandidate (role workbench) changing 3 lead notes in section 2 and adding 2 bass notes in section 0; candidate B (role harmony) changing a chord in section 1; a session record saved with ws::saveDraft (key composer.session) with tasks [melody: running, harmony: waiting_review, bass: queued] and proposals [p1 melody staged -> candidate A revision, p2 harmony staged -> candidate B revision, p3 bass staged with a missing revision]; a person-made alternative branch (must be excluded); assert per-cell counts, items and ids equal the created ids and resolve with snapshotAt; tasks placed by role, bass task "scope not recorded"; p3 "stored candidate not found"; stale marking after the person edits main; no '%' in any text; heads, history size and latest checkpoint unchanged after agentOverlayFor; unreadable record reported
- [X] T005 [P] Write tests/gui/test_agent_overlay_panel.cpp: legacy message; attached workspace with a saved candidate: grid rows = tracks + harmony, columns = sections + outside; cell text has counts and no '%'; selectCell returns the stored revision id and branch; names
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-444/red-phase.log

## Phase 3: User Story 1 - where AI work is pending (P1)

- [X] T007 [US1] Implement diffing and cells in src/arrange/agent_overlay.cpp (buildAgentOverlay)

## Phase 4: User Story 2 - real ids (P1)

- [X] T008 [US2] Implement agentOverlayFor (read snapshots, latestDrafts, branches) and cellText/text in src/arrange/agent_overlay.cpp; panel src/gui/agent_overlay_panel.{h,cpp} with selectCell

## Phase 5: User Story 3 - honest task coverage (P2)

- [X] T009 [US3] Task placement by role, "scope not recorded", stale and missing-candidate notes in src/arrange/agent_overlay.cpp; capability rows in docs/round3/ux/capability-map.md

## Phase 6: Polish

- [X] T010 Release build -j 16; ctest -R "core.agent_overlay|test_agent_overlay_panel|composer|workbench|workspace|^ux\.|^docs\.|^research" -j 16; core-only build + targeted ctest; logs in .autonomy/evidence/MG-444/

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish; T005 parallel with T004.

## Implementation Strategy

MVP = US1 + US2. Optional real validation (owner walkthrough) is separate and not claimed.

## Phase 7: Convergence

- [X] T011 Assert the new-tracks row (-2) and the outside-sections column (-1) in tests/core_standalone/agent_overlay_check.cpp with a candidate that adds a track and a note after the last section per Spec Edge Cases (partial)
