# Tasks: CLI config folder pass-through (MG-3911)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/config-dir.md](contracts/config-dir.md),
[data-model.md](data-model.md), [research.md](research.md)

**Tests**: required by FR-009 (planted stand-in only)

## Phase 1: Setup

- [x] T001 Register `core.factory_config_dir` (tests/core_standalone/factory_config_dir_check.cpp) in tests/core/CMakeLists.txt and `cli.factory_config_dir` (tests/cli/factory/test_factory_config_dir.cpp) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Add to include/midigenesis/ai/factory.h and src/ai/factory/factory_run.cpp the reading of this process's folder (empty is not set, a relative path is `factory.config_dir_invalid`) and the comparison with a consent as text, without touching the folder (FR-004, FR-005)

## Phase 3: User Story 1 - a second factory on the second login (P1)

**Goal**: sends and usage reads receive the folder. **Independent test**: the environment the stand-in records.

- [x] T003 [US1] Add `CLAUDE_CONFIG_DIR` to the list in src/ai/provider/claude_cli_args.cpp; an empty value is not passed (FR-001)
- [x] T004 [P] [US1] Tests: the list in tests/core_standalone/factory_config_dir_check.cpp; the usage read's environment in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 4: User Story 2 - never changes logins silently (P1)

**Goal**: another folder is refused. **Independent test**: zero starts for every planted difference.

- [x] T005 [US2] src/ai/factory/factory_run.cpp: record `claude_config_dir` ("the path as set; absent when the variable is not set or empty, or the arm is not a Claude Code arm") at consent and in each attempt; refuse at the start, pause in the gate and after a usage wait with `factory.config_dir_changed` (FR-002, FR-003)
- [x] T006 [US2] src/ai/factory/factory_interleave.cpp: check every run before the first send; src/cli/factory_batch_cli.cpp: print the folder at consent and check before `--detach` (FR-002, FR-003)
- [x] T007 [US2] Tests in tests/core_standalone/factory_config_dir_check.cpp (rules, start, gate, wait, interleave) and tests/cli/factory/test_factory_config_dir.cpp (the real commands, new consent, detach, API key with the folder set)

- [x] T011 [US2] src/ai/factory/factory_run.cpp: the hold of a session limit counts only attempts on the folder that the run uses now; test in tests/core_standalone/factory_config_dir_check.cpp (FR-010)
- [x] T012 [US1] Test in tests/qt/test_claude_cli_usage_reader.cpp: a shared usage reading of one folder starts a new read for the other (FR-001)

## Phase 5: User Story 3 - the contents stay private (P1)

**Goal**: nothing in the folder is touched. **Independent test**: a planted credentials file.

- [x] T008 [US3] Credentials canary in tests/cli/factory/test_factory_config_dir.cpp: file unchanged, no new entry in the folder, text absent from outputs and run files (FR-005, SC-003)

## Phase 6: User Story 4 - nothing changes without the variable (P1)

**Goal**: same fields and values. **Independent test**: the existing suites and a field check.

- [X] T009 [US4] Check in both new tests that `consent.json`, `run.json` and the attempts hold no new field without the variable, and run the existing factory and Claude Code tests (FR-006, FR-007, SC-004) (met: tests/cli/factory/test_factory_config_dir.cpp:126-137 and tests/core_standalone/factory_config_dir_check.cpp:135-137; cli.factory_config_dir, core.factory_config_dir and the other factory and claude_cli tests passed in the gate on 5a4c65af3e, judged by the independent reader 2026-12-23)

## Phase 7: Polish

- [x] T010 Docs: the second login and both codes in docs/cli/README.md (FR-008)

## Dependencies

T001, T002 → T005 → T006 → T007 → T008 → T009; T003 → T004 → T012; T005 → T011; T010 any time.

## Implementation strategy

T003 is never delivered without T005 and T006: passing the variable without the check would allow a silent switch.

## Phase 8: Follow-up of the lead's review

- [x] T013 Test another login through `factory rerun` in tests/cli/factory/test_factory_config_dir.cpp: refused, then approved again; one planted build without the check (FR-003)

## Results

Planted fault of T013, 2026-12-23, on main's code 5a4c65af3e, whose gate had passed without the patch (.autonomy/evidence/MG-1807/20261223T064613Z). Four independent faults were in this one build (3910, 3911, 3912, 4119); log C:/GIT/MidiGenesis-tmp/mg4119-logs/planted-main-ctest.log, patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-3911-T013.patch: without the comparison of the login folder, cli.factory_config_dir failed with "rerun: another login is refused" (twice, once for each wrong login) and "rerun: nothing was started or written"; core.factory_config_dir failed for the start, the running and the waiting case. The unplanted tests passed in the gate.
