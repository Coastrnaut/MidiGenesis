# Tasks: Build guide commands checked for existence (MG-3784)

**Input**: design documents in `specs/3784-mg-3784-docs-build-guide-commands-checked/`
**Tests**: required by the ledger acceptance (`docs.build_guide_commands_exist`) and FR-007 (self-test).

## Phase 1: Setup

- [ ] T001 Record the subcommand name `build-guide-commands` in tests/governance/repo_structure/repo_check_subcommands.txt (sorted, with a `# MG-3784` header note)

## Phase 2: Foundational

- [ ] T002 Write the reader of known names in tools/repo_check/checks/build_guide_commands.cpp: preset names per kind from `CMakePresets.json`, targets from `add_executable`/`add_library`/`add_custom_target` in `CMakeLists.txt` and `*.cmake` files (skipping `build/`, `.git/`, `out/`, `.claude/`), CMake's own targets, script texts with their `${CMAKE_CURRENT_LIST_DIR}` includes

## Phase 3: User Story 1 - The build guide's commands name things that exist (P1)

**Independent test**: `docs.build_guide_commands_exist` passes with `build guide commands: ... 0 defects`.

- [ ] T003 [US1] Parse fenced blocks and build command lines (environment words, `# or:` comments) and report `HOST`, `PRESET` (unknown or wrong kind), `TARGET`, `SCRIPT`, `OPTION` in tools/repo_check/checks/build_guide_commands.cpp; exit 2 when the guide or `CMakePresets.json` cannot be read; start no process
- [ ] T004 [US1] Add `host=windows` to the PowerShell build blocks and `host=linux` to the Linux shell block in docs/guides/build.md
- [ ] T005 [US1] Register `docs.build_guide_commands_exist` with `mg_add_repo_check` in tests/repo_check/batches/r6-277.cmake, PASS_REGULAR_EXPRESSION on the clean summary with 0 defects

## Phase 4: User Story 2 - A wrong name is refused (P1)

**Independent test**: `mg_repo_check build-guide-commands --self-test` reports every planted case.

- [ ] T006 [US2] Self-test in tools/repo_check/checks/build_guide_commands.cpp: clean planted tree, unknown preset (`PRESET`), build preset given to `cmake --preset` (`PRESET` kind), unknown target, missing `-P` script, unread `-D` variable, block without `host=`, unknown host name, unreadable guide (exit 2)

## Phase 5: Polish

- [ ] T007 Build `mg_repo_check`, re-run `cmake --preset windows-msvc-ninja`, run `docs.build_guide_commands_exist`, the self-test test and `^governance\.(repo_check_list|cmake_script_policy|r6_test_honesty|interface_index)$`; tick the tasks

## Dependencies

T001 and T002 first; T003 needs T002; T004 and T005 can run beside T003; T006 needs T003; T007 last.
MVP: User Story 1.
