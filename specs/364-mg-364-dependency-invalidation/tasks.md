# Tasks: MG-364 Dependency invalidation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/dependency-invalidation.md
**Tests**: required (test-first; red phase in `.autonomy/evidence/MG-364/`).

## Phase 1: Setup

- [X] T001 Declare the contract API with stubs in include/midigenesis/orchestration/dependency_invalidation.h and src/orchestration/dependency_invalidation.cpp
- [X] T002 Register `core.dependency_invalidation` (tests/core_standalone/dependency_invalidation_check.cpp) in tests/CMakeLists.txt

## Phase 2: User Story 1 - harmony changes mark only dependent work stale (P1)

- [X] T003 [P] [US1] tests/unit/test_dependency_invalidation.cpp: song with harmony over 16 bars, tasks verse drums (bars 1..8), chorus bass (9..16), harmony (song), review (song), melody reading motif "hook" (1..8) and lead bars 1..4 with an explicit narrow read set; change the chord of bar 10 -> chorus bass and review stale; verse drums, melody and the harmony task (reads plan, constraints and locks only) retained
- [X] T004 [P] [US1] tests/core_standalone/dependency_invalidation_check.cpp: one stale, one retained, read-set JSON round trip
- [X] T005 [US1] Red phase log
- [X] T006 [US1] Implement ReadSet JSON (`mg.task.reads/1`), defaultReadSet per kind, upstreamChange (coordinator footprint chord bars and note cells on both versions, motif diff, constraint diff, plan diff) and staleReasons in src/orchestration/dependency_invalidation.cpp

## Phase 3: User Story 2 - motif and lock changes (P1)

- [X] T007 [P] [US2] Add motif change ("hook") and lock changes (note in bar 3 of Lead, whole track, chord, section) cases to tests/unit/test_dependency_invalidation.cpp, plus constraint and plan cases, no-op revision, empty read set, final tasks skipped
- [X] T008 [US2] Implement lock change location (track = all bars; note, chord, section bars in both versions) and evaluateInvalidation (final tasks skipped; candidates: task reads plus own footprint notes)

## Phase 4: User Story 3 - durable labels (P2)

- [X] T009 [P] [US3] Add tests: recordStaleLabels appends `task.stale` / `candidate.stale` events; reopen shows identical labels; re-run creates none; offerableCandidates excludes stale candidates; invalidateTaskCandidates over MG-363 candidates; no branch head or candidate changes
- [X] T010 [US3] Implement recordStaleLabels, staleLabels, offerableCandidates and invalidateTaskCandidates

## Phase 5: Polish

- [X] T011 Research note docs/round3/research/mg-364-dependency-invalidation.md; source S633; research checks
- [X] T012 Release and core builds; targeted tests; logs; commit

## Dependencies

T001 -> T002 -> US1 -> US2 -> US3 -> polish.

## Phase 6: Convergence

- [X] T013 Derive a durable session task's reads (readSetFor: stored mg.task.reads/1 or the default of its kind and region) in include/midigenesis/orchestration/dependency_invalidation.h with readSetsOfDurableSessionTasks in tests/unit/test_dependency_invalidation.cpp, per Assumptions (read sets stored in tasks.read_set) (partial)
