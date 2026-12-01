# Tasks: MG-332 CLI bridge

**Input**: specs/332-mg-332-cli-bridge/ (plan.md, spec.md, contracts/ws-cli.md, data-model.md, research.md, quickstart.md)
**Tests**: required (constitution V, test-first): red log before implementation.

## Phase 1: Setup

- [X] T001 Merge main until include/midigenesis/workspace/document_bridge.h and include/midigenesis/mcp/song_workspace.h exist; confirm `ServerOptions::songWorkspace` in include/midigenesis/mcp/server.h
- [X] T002 Create src/cli_ws/CMakeLists.txt (mg_ws_cli static library, midigenesis_ws, midigenesis_ws_mcp; link guards: mg_ws_cli links only mg_core and mg_workspace_qt; midigenesis_ws links only mg_ws_cli; midigenesis_ws_mcp links only mg_ws_cli and mg_mcp) and add_subdirectory(cli_ws) under MIDIGENESIS_BUILD_QT in src/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Add pure `std::string projectText(const Composition&)` to include/midigenesis/core/project.h and use it in saveProject in src/core/project.cpp (bytes unchanged)
- [X] T004 Add non-writing `probeLock(dir)` (try a byte-range lock with fail-immediately, release, parse the description; never creates or writes the lock file) to include/midigenesis/workspace_qt/project_lock.h and src/workspace_qt/project_lock.cpp
- [X] T005 Declare `int mg::wscli::run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, std::istream& in)` and exit-code constants (0,2,3,4,5,6,7; static_assert-checked) in src/cli_ws/ws_cli.h

## Phase 3: User Story 1 - Inspect (P1)

- [X] T006 [P] [US1] Write tests info/history (fields, --json, in-use while a second handle holds the lock, not-a-workspace exit 3, nothing created, database and lock bytes unchanged) in tests/workspace_qt/test_ws_cli.cpp
- [X] T007 [US1] Record the red-phase log in .autonomy/evidence/MG-332/red.log
- [X] T008 [US1] Implement info and history (read-only SqliteWorkspaceStore open, WorkspaceService::open, probeLock; history limit "1..1000", default 20) in src/cli_ws/ws_cli.cpp

## Phase 4: User Story 2 - Validate (P1)

- [X] T009 [P] [US2] Write tests: clean workspace exit 0 with counts; damaged copy exit 5 (or 3 when the engine cannot open it) and the copy unchanged by the check, in tests/workspace_qt/test_ws_cli.cpp
- [X] T010 [US2] Implement validate (integrityProblems + snapshot of every branch head) in src/cli_ws/ws_cli.cpp

## Phase 5: User Story 3 - Export (P1)

- [X] T011 [P] [US3] Write tests: .mgproj export reloads via loadProject with contentHash(Score) equal to the revision scoreHash; .mid export parses with readSmf; existing target refused (exit 7) unless --overwrite; target inside the workspace refused; unknown branch/revision refused, in tests/workspace_qt/test_ws_cli.cpp
- [X] T012 [US3] Implement export (formats mid|mgproj|json from --format or extension; writeTextAtomic without backup; canonical-path containment check) in src/cli_ws/ws_cli.cpp

## Phase 6: User Story 4 - Shared commands as the person (P2)

- [X] T013 [P] [US4] Write tests: create in missing/empty dir, refusal on non-empty dir; command change.commit authored "user" even with "actor" in params; stale token exit 7; write while lock held exit 7 with unchanged history; request over 1 MiB exit 4, in tests/workspace_qt/test_ws_cli.cpp
- [X] T014 [US4] Implement create and command (read commands read-only; write commands "branch.create, change.commit, revision.restore, checkpoint.create" via openWorkspaceDirectory and executeCommand with hostActor(Host::Cli)) in src/cli_ws/ws_cli.cpp
- [X] T015 [US4] Implement src/cli_ws/main.cpp (UTF-8 arguments, binary stdout)

## Phase 7: User Story 5 - Workspace MCP host (P3)

- [X] T016 [US5] Implement src/cli_ws/mcp_main.cpp: --workspace DIR, read-only unless --grant-propose (then lock, exit 7 when held), ServerOptions::songWorkspace bound, stdio loop as midigenesis_mcp
- [X] T017 [US5] Process test (tools/list has song.info and no approval tool; song.info works; song.propose refused without grant) in tests/scripts/ws_cli_check.py

## Phase 8: Polish and cross-cutting

- [X] T018 [P] Process test with real executables and workspace_lock_holder (reads exit 0 while held, writes exit 7, legacy `midigenesis --help` text unchanged) in tests/scripts/ws_cli_check.py; register test_ws_cli and ws_cli_check in tests/workspace_cli.cmake (RUN_SERIAL for the process test)
- [X] T019 [P] Add src/cli_ws to SCANNED in scripts/workspace_access_check.py
- [X] T020 [P] User guide docs/guides/workspace-cli.md; research note docs/round3/research/mg-332-cli-bridge.md; source S590 in docs/research/sources.json and docs/research/source-register.md; run `python -I scripts/research_check.py`
- [X] T021 Release build, targeted ctest, Qt-free core build and core ctest; logs in .autonomy/evidence/MG-332/

## Dependencies

T001 -> T002 -> T003..T005 -> US1 (T006..T008) -> US2, US3, US4 (independent of each other, same source file so sequential) -> US5 -> Polish.

## Parallel examples

T006, T009, T011, T013 (test writing) can be drafted together; T019 and T020 are independent of code.

## Implementation strategy

MVP = US1 (inspect). Then validate and export (P1), shared commands (P2), MCP host (P3).

## Phase 9: Convergence

- [X] T022 Report an existing but unopenable workspace database as a validation problem (exit 5) in src/cli_ws/ws_cli.cpp cmdValidate per US2/AC2 (partial)
- [X] T023 Add a process check that midigenesis_ws_mcp --grant-propose on a free workspace serves, exits 0 and releases the project lock in tests/scripts/ws_cli_check.py per FR-013 (partial)
