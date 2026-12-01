# Tasks: MG-443 Region locks

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/region-locks.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-443-region-locks.md (S621 new; S620 also informs), register S621 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.region_locks` (`region_locks_check: OK`) in tests/arrangement.cmake; Qt test tests/gui/test_region_lock_panel.cpp is globbed

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/core/region_locks.h and include/midigenesis/arrange/region_locks.h per contracts/region-locks.md ("id" = "rl" + 1..999999; "0 <= start < end <= 2^40"; "reason 1..200 bytes, no control characters"; "at most 256 locks"; kinds non-empty); add `regions` to orch::LockSummary in include/midigenesis/orchestration/state.h; stubs in src/core/region_locks.cpp and src/arrange/region_locks.cpp
- [X] T004 Write tests/core_standalone/region_locks_check.cpp: model round-trip/validation/limits/ids; boundary matrix (FR-003, SC-001) for notes (inside, end == start, start == end, sounding across, one tick in/out at both ends, zero-length), controls (tick == start inside, tick == end outside), chords, track scoping and all-tracks, kinds; overlapping locks; removal exemption; changed lock; malformed fail-closed; lockSummaryToJson byte-identical without regions; workspace on MemoryWorkspaceStore: agent AgentPatch touching protected material refused `ws.service.locked`, outside accepted, agent change to the lock list refused `ws.service.not_permitted`, person add/remove through DocumentBridge committed as lock_change, workbench saveCandidate refused, new service on the same store keeps the locks, restore of the pre-lock version removes them; .mgproj save/load round-trip; MG-442 adaptation reports region violations
- [X] T005 [P] Write tests/gui/test_region_lock_panel.cpp: names; add from section/track/chord/note/range scopes with reason (exact ticks); empty reason refused; one undo step each; remove; list shows bars, tracks, kinds and reason; explanation of a refusal names the reason
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-443/red-phase.log

## Phase 3: User Story 1 - protect a range with a reason (P1)

- [X] T007 [US1] Implement the core model (parse/serialize/validate/digest/covers) in src/core/region_locks.cpp and person operations (regionLockFor, addRegionLock, removeRegionLock, regionLockText) in src/arrange/region_locks.cpp

## Phase 4: User Story 2 - exact bounds everywhere (P1)

- [X] T008 [US2] Implement regionLockViolations in src/core/region_locks.cpp and call it from orch::lockViolations; add region keys to lockSummaryOf/lockSummaryToJson (key only when non-empty) in src/orchestration/state.cpp; explainViolations in src/arrange/region_locks.cpp

## Phase 5: User Story 3 - person-only, durable (P1)

- [X] T009 [US3] Include region keys in the lock-key sets of src/workspace/service.cpp and src/workspace/document_bridge.cpp
- [X] T010 [US3] Implement the undocked RegionLockPanel in src/gui/region_lock_panel.{h,cpp} (StudioDocument::apply, one undo step) and capability-map rows in docs/round3/ux/capability-map.md

## Phase 6: Polish

- [X] T011 Release build -j 16; ctest -R "core.region_locks|test_region_lock_panel|core.arrangement_templates|core.section_edit|core.track_ops|core.harmony_lane|workspace|envelope|orchestration|mcp_song" -j 16; core-only build + targeted ctest; logs to .autonomy/evidence/MG-443/

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish. T005 parallel with T004.

## Implementation Strategy

MVP = US1 + US2 (locks recorded and enforced by the shared check); US3 completes person-only lock changes and the panel.
Optional real validation (owner walkthrough) is separate and not claimed.

## Phase 7: Convergence

- [X] T012 Name the reason of every region lock in workspace lock refusals (src/workspace/service.cpp message via a core describeLockViolations in src/core/region_locks.cpp) and assert it in tests/core_standalone/region_locks_check.cpp per US2/AC1 (partial)
