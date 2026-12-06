# Tasks: Operator wrapper (MG-729)

**Input**: specs/729-mg-729-operator-wrapper-convenience-entry-point-for-rec/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: named, test-first: governance.r6_operator_wrapper_table, governance.r6_operator_wrapper_schema, governance.r6_operator_exit_codes, cli.r6_operator_wrapper_smoke.

## Phase 1: Setup

- [X] T001 Register the four tests (CMake scripts, `-DPYTHON=${Python3_EXECUTABLE} -DREPO=... -DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>`, PASS_REGULAR_EXPRESSION `<name>: OK`, TIMEOUT 300) in tests/governance/CMakeLists.txt and tests/cli/CMakeLists.txt
- [X] T002 Add a `--write-root DIR` entry point to tests/r6/runner/plant.py that writes the planted runner root (no bins, no git) into DIR

## Phase 2: Foundational

- [X] T003 Write scripts/experiments/studio.py: `EXIT` table (ok 0, internal 1, usage 2, io 3, validation 5, refused 7), `OpError`, `VERBS`, `TEMPLATES`, JSON output `mg.r6.operator/0`, `main()`; session folder name `^[A-Za-z0-9._-]{1,64}$`
- [X] T004 In scripts/experiments/studio.py implement the child starter (argv list, no shell, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS on Windows, Qt bin prepended to PATH from the build tree's CMakeCache `Qt6_DIR`, session scratch cwd, one child at a time) and the transcript writer (`mg.r6.operator.transcript/0`, anchored paths `{root}`, `{scratch}`, `{bin}`, `{sessions}`)

## Phase 3: User Story 1 - studio commands recorded (P1)

- [X] T005 [US1] Write tests/r6/operator/wrapper/wrapper_schema.cmake (unknown command 2, unknown op flag 2, unknown param 5 `field nope`, bad pattern 5 `field n`, missing required 5 `field spec`, transcript child count unchanged)
- [X] T006 [US1] Implement `op studio` in scripts/experiments/studio.py: catalog cache (template `catalog`), build identity (template `version`), words lookup, params validation (additionalProperties, type, enum, pattern, minLength/maxLength, required), child run (template `studio`), outcome `completed` / `step_unexpected_exit` (`--expect`, default 0)

## Phase 4: User Story 2 - plan, run, status, verify, replay, report (P1)

- [X] T007 [US2] Write tests/r6/operator/wrapper/wrapper_smoke.cmake (plan E93 + run on the planted root, studio info, failing step once, status/verify/report/replay, tampered build 7, `--cross-build`, tampered stdout hash replay_mismatch, deleted record chain_broken, unknown session 3, every child in the transcript)
- [X] T008 [US2] Implement `op plan` and `op run` in scripts/experiments/studio.py (templates `runner-dry-run`, `runner`; plan.json and header plan_sha256; step check against expected exits; no retry)
- [X] T009 [US2] Implement `op status`, `op verify`, `op replay` (`--cross-build`), `op report` in scripts/experiments/studio.py

## Phase 5: User Story 3 - one exit table, one template table (P2)

- [X] T010 [P] [US3] Write tests/r6/operator/wrapper/exit_codes.cmake (EXIT equals the R6-061 rows of the catalog exit_codes; no literal exit numbers; planted `"extra": 11` and `return 4` copies rejected)
- [X] T011 [P] [US3] Write tests/r6/operator/wrapper/wrapper_table.cmake (VERBS and TEMPLATES equal the op-cli.md tables; planted undocumented template rejected)
- [X] T012 [US3] Write docs/lab/engineering/rounds/round6/operator/op-cli.md (verb table, template table, transcript schema, exit table, outcomes, no-guard and offline statements)

## Phase 6: Polish

- [X] T013 Mark the delivered rows `exists` in docs/lab/engineering/rounds/round6/operator/operator-contract.md (plan, run, verify, replay, report, scripts/experiments/studio.py) and add studio.py to scripts/experiments/README.md
- [X] T014 Re-configure, build, run the four tests plus `docs.r6_operator_guide_commands` and `governance.r6_no_python_tooling`; record results in quickstart.md

## Dependencies

T001-T002 -> T003 -> T004 -> US1 (T005, T006) -> US2 (T007-T009) -> US3 (T010-T012) -> T013 -> T014. T010/T011 parallel.

## Implementation strategy

MVP = US1 (recorded studio calls with validation); then plan/run and the session verbs; then the governance tables.

## Phase 7: Convergence

- [X] T015 Add a `{home}` anchor (the user's home folder, last in the anchor order) to `Session.anchors` in scripts/experiments/studio.py and list it in docs/lab/engineering/rounds/round6/operator/op-cli.md, so no recorded argv carries a home path per plan: constraints (partial)
- [X] T016 Record in specs/729-mg-729-operator-wrapper-convenience-entry-point-for-rec/research.md the lead decision that the runner templates start this repository's runner (`{repo}`), not `{root}`'s, because `--root` may name a planted root without the runner, per plan: template table (contradicts)
