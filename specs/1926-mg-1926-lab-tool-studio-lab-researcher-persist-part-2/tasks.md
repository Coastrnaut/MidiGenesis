# Tasks: Metric oracle independence with a hand-checked planted value (MG-1926)

## Phase 3: User Story 1 (P1)

**Independent test**: `governance.oracle_independence` passes with "hand-checked planted value: 2/2".

- [ ] T001 [US1] Add `runHand(path)` to tests/oracles/metric_family/checks.{h,cpp}: read the file's `song` object with `docFromJson`, print every value of the eleven symbolic families as `id<TAB>value` (`unknown` when not computable); exit 2 naming the file when unreadable
- [ ] T002 [US1] Wire `hand <song.json>` into tests/oracles/metric_family/main.cpp (usage text updated)
- [ ] T003 [P] [US1] Write tests/oracles/metric_family/hand/planted_song.json: one melodic track, C4 480, E4 480, G4 960 ticks; `expect` pitch.range_semitones 7 (exact) and pitch.class_entropy_weighted 1.5 (tol 1e-12), each with its working
- [ ] T004 [US1] Extend tests/oracles/OracleIndependenceTest.cmake with step 4 (run `hand`, compare every `expect` entry, then a wrong-value case for range 8 that must mismatch) and the new pass line; pass `-DMETRIC_ORACLE=$<TARGET_FILE:mg_oracle_metric_family>` and `-DHAND=...` and update PASS_REGULAR_EXPRESSION in tests/oracles/CMakeLists.txt

## Phase 4: Polish

- [ ] T005 Build `mg_oracle_metric_family`; run `governance.oracle_independence`, `oracle.metric_families`, `governance.r6_test_honesty`, `governance.cmake_script_policy`

## Dependencies

T001 -> T002 -> T004; T003 parallel; T005 last.
