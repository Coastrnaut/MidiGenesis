# Tasks: Kick detection from the declared kit (new metric versions)

**Input**: Design documents from `specs/1687-mg-1687-studio-window-musician-measure-part-5/`
**Tests**: requested by the acceptance criterion (the pitch-24 kit fixture).

## Phase 1: Setup

- [ ] T001 Register test `core.kick_rule_v2` (program `kick_rule_check`, pass line `kick_rule_check: OK`) in tests/arrangement.cmake and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it

## Phase 2: Foundational

- [ ] T002 Add the kick rule to include/midigenesis/analysis/rhythm_relationship.h and src/analysis/rhythm_relationship.cpp: `analysis.kick_keys` = "comma-separated whole numbers 0..127", invalid -> ignored as a whole; per drum track (role drums/percussion or channel index 9): kick-named (word "kick"/"kicks" in name or group) -> every note, else declared keys, else 35/36

## Phase 3: User Story 1 - remapped kit measured (P1) MVP

- [ ] T003 [US1] Write the pitch-24 fixture and its key-36 twin plus the kick-named and undeclared cases in tests/core_standalone/kick_rule_check.cpp
- [ ] T004 [US1] Append `groove.kick_bass_alignment_v2` (version 2, versioned family, v1 formula with the kick rule, explanation names the rule) in src/analysis/metric_versioned.cpp and its relations row in src/analysis/metric_relations_data.cpp

## Phase 4: User Story 2 - relationship check v2 (P2)

- [ ] T005 [US2] Add `kickBassRelationshipV2` (v1 semantics, kicks of the given track by the kick rule) in src/analysis/rhythm_relationship.cpp and check it against the twin in tests/core_standalone/kick_rule_check.cpp

## Phase 5: User Story 3 - frozen records keep values (P1)

- [ ] T006 [US3] Regenerate the appended-row goldens (docs/metrics/metric-registry.json, tests/resources/generated/reference/metrics/metric-catalog.md, the round6 metric-relations view, tests/cli/studio/album_export/r6_studio_analyze_composite.cmake new pin versions with tests/fixtures/r6_registry_report/analyze_composite_all_report.json, tests/fixtures/r7/seam_table/oracle.json) and confirm no v1 value moves

## Phase 6: Polish

- [ ] T007 Run the two planted faults of quickstart.md, record the results there, run the targeted tests (`^core\.kick_rule_v2$`, the analysis/registry/composite/seam tests, `^governance\.(interface_index|r6_test_honesty)$`) and delete RESUME.md

## Dependencies

T001, T002 -> T003, T004 -> T005 -> T006 -> T007. US2 depends on the rule (T002) only.

## Parallel examples

T003 and T004 touch different files and can be written together after T002.

## Implementation strategy

MVP is US1 (T001-T004); US2 and US3 follow in the same branch.
