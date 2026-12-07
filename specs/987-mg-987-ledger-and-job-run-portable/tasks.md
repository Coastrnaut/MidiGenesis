# Tasks: tools/ledger and tools/job_run on the platform seam (MG-987)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/r7-portable-test.md, quickstart.md
**Tests**: requested (FR-005): `ledger_cpp.r7_portable`; existing ledger_cpp case sets must stay green.

## Phase 1: Setup

- [X] T001 Copy the slot's built mg_ledger.exe (ledger sources unchanged, MG-986 merged in the branch) to the scratchpad as the old binary

## Phase 2: Foundational

- [X] T002 Link mg_platform into mg_ledger_lib in tools/ledger/CMakeLists.txt and update its portable-rule comment

## Phase 3: User Story 1 - ledger on the seam (P1)

- [X] T003 [US1] tools/ledger/process.cpp: run git and the Spec Kit scripts through `mg::platform::runCommand` (which quotes with `quoteArgument` and runs `runShellPipe`, stdin and stderr through temp files with cleanup); no `_WIN32`, no pipe call; update tools/ledger/process.h header comment
- [X] T004 [P] [US1] tools/ledger/reports.cpp: `kWindows` flag, `pathSortKey` and `platformNewlines` through the seam traits (`kCaseInsensitiveFileNames`, `toTextNewlines`)
- [X] T005 [P] [US1] tools/ledger/text.cpp: `nativeRel`, `encodeStdout`, `decodeLocale` through `if constexpr (mg::platform::kWindows)`
- [X] T006 [P] [US1] tools/ledger/validate.cpp and tools/ledger/bind.cpp: checklist ordering through `kCaseInsensitiveFileNames`, Windows flag through `kWindows`
- [X] T007 [US1] Remove the `tools/ledger/process.cpp` shell-launch entry from tools/repo_check/checks/tooling_portable.cpp
- [X] T008 [US1] Write tests/ledger_cpp/r7_portable.cmake per contracts/r7-portable-test.md (scan list tools/ledger; patterns `_WIN32`, `windows.h`, `popen(`, `_popen(`, `_wpopen(`; line comments skipped; planted self-test) and register `ledger_cpp.r7_portable` in tests/ledger_cpp/CMakeLists.txt (PASS_REGULAR_EXPRESSION `r7_portable: OK`, LABELS governance;ledger_cpp)
- [X] T009 [US1] Build; run the ledger_cpp case sets, `ledger_cpp.r7_portable` and `governance.r6_tooling_portable*`; compare old and new `mg_ledger --root <slot> validate` (stdout, stderr, exit code)

## Phase 4: User Story 2 - job_run on the seam (P2; only after chore C23 is on main)

- [X] T010 [US2] Check `git log main --oneline | grep -i C23`; when present, `git merge main` and commit the merge
- [X] T011 [US2] Add the tree-owning runner primitive to include/midigenesis/core/platform.h (`mg::platform::runOwnedTree`) and src/platform/tree_runner_windows.cpp / tree_runner_posix.cpp, picked by src/CMakeLists.txt (Windows: tools/job_run/main.cpp job-object code moved verbatim incl. C23's changes; POSIX: execvp)
- [X] T012 [US2] tools/job_run/main.cpp on the primitive (no `_WIN32`), tools/job_run/CMakeLists.txt links mg_platform; remove its tooling_portable allowlist entry (FR-003); add tools/job_run to the r7_portable scan list
- [X] T013 [US2] Build; run the build-token and job-run tests (`governance.build_token`, `governance.job_run` with 12 cases) and `ledger_cpp.r7_portable`

## Phase 5: Polish

- [X] T014 Linux compile of mg_ledger (and mg_job_run) from this commit when WSL has a toolchain; otherwise record "not run: no GCC/CMake in WSL"
- [X] T015 Commit; report SC-001..SC-005

## Dependencies

T001 before T003..T006. T002 -> T003..T006 (parallel) -> T007 -> T008 -> T009. T010 gates T011..T013. MVP: US1.
