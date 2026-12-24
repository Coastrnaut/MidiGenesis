# Tasks: MG-1630 a failed compose leaves no files behind

**CTest regex**: `^backlog\.cap_0228\.ac01_failed_compose_leaves_no_files$`
**Area regex**: `^(backlog\.cap_0228|cli\.r6_compose_empty_folder|cli\.r6_migration_note)$`

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-open-first`: in `cmdCompose` call `openForWrite(dir)` instead of `openExistingForWrite(dir)` -> a database is
  left in the empty folder (the new check and the listing fail) and the later create is refused.
- `planted-lock-file`: before the refusal write an empty `workspace.lock` (kLockFileName, project_lock.h:21) and, in a
  second run, a hidden `.probe` file into the folder -> the listing check fails both times (proves a lock file and
  hidden names are seen).
- `planted-silent`: drop "nothing was created" from the ws.cli.not_workspace message -> the message check fails.

## Phase 1: Setup

- [X] T001 Merge main into the slot branch; build Release (midigenesis_ws, midigenesis) with the build token (2026-12-24: main merged at c19db16304; C:/GIT/MidiGenesis-tmp/group-logs/g2/build-1.log)

## Phase 2: User Story 1 - Start over after a compose in the wrong folder (P1)

**Independent test**: the AC name runs the MG-878 script in its own work folder and passes with "refusals=6".

- [X] T002 [US1] tests/cli/ws_paths/compose_empty_folder.cmake: after the listing comparison add
  `foreach(f workspace.sqlite workspace.lock)` `if(EXISTS "${dir}/${f}") message(FATAL_ERROR "${kind} ${cmd}: ${f} was
  left in the folder")` (kDatabaseFileName and kLockFileName, include/midigenesis/workspace_qt/project_lock.h:21-22);
  accept optional `-DNAME=` (default `cli.r6_compose_empty_folder`) and print `"${NAME}: OK refusals=${cases} ..."`;
  update the header comment (MG-1630 backlog.cap_0228.ac01_failed_compose_leaves_no_files)
- [X] T003 [US1] tests/cli/CMakeLists.txt after line 950: `add_test(NAME backlog.cap_0228.ac01_failed_compose_leaves_no_files
  COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cap0228_ac01_compose"
  "-DNAME=backlog.cap_0228.ac01_failed_compose_leaves_no_files" -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_paths/compose_empty_folder.cmake")`;
  add it to the `set_tests_properties(...)` at :955 (TIMEOUT 900, the same ENVIRONMENT), and set PASS_REGULAR_EXPRESSION
  "backlog\\.cap_0228\\.ac01_failed_compose_leaves_no_files: OK refusals=6"
  Note (2026-12-23, group 2): T002 and T003 written in the code copy, not yet built or run (boxes stay open until the build and test log); planted faults as patches
  C:/GIT/MidiGenesis-tmp/spec-handover/planted-1630-{open-first,lock-file,silent}.patch (the lock-file plant writes only
  workspace.lock; the listing and the by-name check both see it). T001 and T004 wait for the build slot.

## Phase 3: Polish

- [X] T004 (2026-12-24, group 2, slot-2b at 9f94360627: the regex and the area regex passed, group-logs/g2/test-final.log; agent-ninja-product 4648 of 4659 passed, test-product.log: the 11 others are 7 tests whose programs this slot didn't build, governance.interface_index (stale on main, renewed in the last commit), governance.r6_test_honesty (the same unbuilt programs), governance.r7_skills_executables and backlog.cap_0272.ac03 (python and mg_evidence_poll not found in this slot); none touches this feature's files; plants red, converge.md) Re-run the configure preset (CMake file changed); run the CTest regex and the area regex through the test token
  and `ctest --preset agent-ninja-product` (tests/ changed); apply each planted fault, confirm failure, revert
- [X] T005 Report: already implemented on main via MG-878 (src/cli_ws/ws_cli.cpp:636-648, test cli.r6_compose_empty_folder) (2026-12-24: reported to the lead; the lines are now ws_cli.cpp:831-839, see converge.md)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Strategy

About 0.5 h. No product change; offline; no provider or spend. Song kinds: workspace songs.
