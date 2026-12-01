# Tasks: MG-432 Timeline hierarchy

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/hierarchy-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Register S510 and S511 in docs/research/sources.json (feature_map MG-432) and docs/research/source-register.md; write docs/round3/research/timeline-hierarchy.md; run `python -I scripts/research_check.py`
- [X] T002 Add `timeline` to MG_CORE_MODULES in src/CMakeLists.txt; create tests/timeline.cmake (included from tests/CMakeLists.txt) registering CTest `core.timeline_hierarchy` (PASS_REGULAR_EXPRESSION `timeline_hierarchy_check: OK`) and `core.timeline_readonly` (Python, `timeline readonly: OK`)

## Phase 2: Foundational

- [X] T003 Declare the contract types and `Timeline` in include/midigenesis/timeline/hierarchy.h exactly as contracts/hierarchy-contract.md (private default constructor; const queries only)
- [X] T004 Write tests/core_standalone/timeline_hierarchy_check.cpp with a brute-force oracle (per note: linear scan of sections sorted by (begin, index) for the earliest containing section, else the gap between neighbours) covering US1-US3, refusals, randomized songs (>= 200 seeds, variable meters), byte-identical song, staleness after note edit / section move / mute / plan text change, static_asserts on const query return types and non-default-constructibility, and a 160-bar 100,000-note build with printed timing
- [X] T005 [P] Write tests/scripts/timeline_readonly_check.py: fail if any file in include/midigenesis/timeline or src/timeline includes `midigenesis/workspace/`, a Qt header (`<Q`) or a network header, calls `saveProject`, `loadProject`, `std::ofstream`, `fopen` or `writeFile`, or defines a `toJson`/`fromJson` function (the model is never persisted)
- [X] T006 Stub src/timeline/hierarchy.cpp (build returns an empty model) and record the failing run in .autonomy/evidence/MG-432/red-phase.log

## Phase 3: User Story 1 - structure at a glance (P1)

- [X] T007 [US1] Implement section entries in src/timeline/hierarchy.cpp: begin = barToTick(startBar), end = barToTick(startBar + bars); `timeline.section_range` for "bars <= 0, startBar < 0, or end beyond roll::kMaxTick / bar index overflow"; key "sec1/<index>/<startBar>/<label>"; overlap flags
- [X] T008 [US1] Implement the region partition (data-model "Region construction"), bar-rounded endTick, `regionAt` by binary search
- [X] T009 [US1] Implement lanes and clips: song order; note validity like MG-407 (duration > 0, pitch 0..127, start >= 0, end <= kMaxTick; others counted in rejected); `timeline.duplicate_track_id`; `timeline.too_many_notes` above maxNotes; clip statistics noteCount, lockedNotes (note or track lock), firstStart, lastEnd

## Phase 4: User Story 2 - never a second song (P1)

- [X] T010 [US2] Implement `songFingerprint` (sha256Hex of toJson(song).dump()), `fingerprint()`, `isCurrentFor`; confirm no mutation path in src/timeline/hierarchy.cpp (asserted by T004/T005)

## Phase 5: User Story 3 - plan provenance (P2)

- [X] T011 [US3] Implement plan status via orch::wb::planState in src/timeline/hierarchy.cpp: None (no `mgl.plan`), Unloadable (parse fails), Matched (same count and every index name == label and bars equal), Detached otherwise; per-section source Plan iff index matches

## Phase 6: Polish

- [X] T012 Release build -j 16; `ctest --preset windows-msvc-release -R "core\.timeline_" -j 16`; core-only configure/build/ctest; save .autonomy/evidence/MG-432/verification.log (Debug not built by the agent per owner speed rules)

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish. T005 parallel with T004.

## Implementation Strategy

MVP = US1 + US2 (exact derived hierarchy that cannot become an authority); US3 adds plan provenance.

## Phase 7: Convergence

- [X] T013 Add a built-in negative self-test to tests/scripts/timeline_readonly_check.py (forbidden include, persistence call and toJson definition snippets must each be detected) and run it before the scan, per plan: proof step 4 (partial)
