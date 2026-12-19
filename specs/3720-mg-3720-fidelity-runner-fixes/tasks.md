# Tasks: Fidelity runner fixes (MG-3720)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md

## Phase 1: Foundational

- [X] T001 Start the poller in its own temp folder (child folder stays in the launch spec) in tools/evidence/proc.cpp
- [X] T002 Route `product()` through `runTimed` with `--stage-timeout` (whole number 1..86400, default 600); not started -> runner fault exit 5 `evidence.validation.runner_fault`; no exit -> `STAGE:timeout` (c02) in tools/evidence/fidelity_commands.cpp
- [X] T003 Accept `--members` as members.tsv or members.json (members.tsv beside it must hash to the recorded sha, else runner fault) for fidelity-run and fidelity-report in tools/evidence/fidelity_commands.cpp

## Phase 2: User Story 1 - both stages use the member's dialect (P1)

- [X] T004 [US1] Pass `--dialect D` to the import stage and the export stage from the row dialect in tools/evidence/fidelity_commands.cpp
- [X] T005 [US1] P4 contract: `midi-export` of the industrial import with `--dialect industrial` in tests/cli/chart_import.cmake

## Phase 3: User Story 2 - set B dialect (P1)

- [X] T006 [US2] Add `--set-b-dialect funk|industrial` (bad value: exit 2), member dialect check before run.json (empty set A dialect, or set B without the option: runner fault), record `set_b_dialect` and `stage_timeout_s` in run.json in tools/evidence/fidelity_commands.cpp

## Phase 4: User Story 3 - paths reach the product unchanged (P1)

- [X] T007 [US3] Stub product records its arguments beside OUT; planted member folder with `%`, a space and an apostrophe (and `"` off Windows); assert byte-identical path and no exit -1 in tests/evidence/fidelity/test_fidelity.cpp
- [X] T008 [US3] Pass the mg_evidence_poll path to the test and call setProgramPath in tests/evidence/CMakeLists.txt and tests/evidence/fidelity/test_fidelity.cpp

## Phase 5: User Story 4 - probe and timeout (P2)

- [X] T009 [US4] Probe each stage once per dialect in `OUT/work/probe-D/` before run.json; not started, timeout or exit 2 -> runner fault naming stage and dialect; probe folder removed, in tools/evidence/fidelity_commands.cpp
- [X] T010 [US4] Stub modes: dialect `usage` exits 2, a member named `hang` sleeps; tests for probe fault (no run.json, no rows), missing product, and a timeout row with `--stage-timeout 2` in tests/evidence/fidelity/test_fidelity.cpp

## Phase 6: User Story 5 - input integrity and members.json (P2)

- [X] T011 [US5] Hash each member's bytes; mismatch -> c01 `input_sha_mismatch`, no stage, in tools/evidence/fidelity_commands.cpp
- [X] T012 [US5] Tests: changed member gives `input_sha_mismatch`; report from members.json equals report from members.tsv; mismatching members.json refused, in tests/evidence/fidelity/test_fidelity.cpp

## Phase 7: Polish

- [X] T013 Update fidelity-run and fidelity-report usage text; build mg_evidence, mg_evidence_poll, mg_evidence_fidelity_test, midigenesis; run evidence.fidelity_* and cli.chart_import

## Dependencies

T001 before T002; T002 before T009/T010; T004 and T006 before T007; tests after their code. US1..US5 share one file, so
they run in order.

## Implementation strategy

MVP: T001-T006 (the T015 defects). Then probe, integrity and tests.
