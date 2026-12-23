# Tasks: validate, health and the write guard report damage in the history graph (MG-4050)

**Tests**: required (each AC on the command line with its planted fault).

## Phase 1: Survey (before the code is final)

- [ ] T001 Survey with the built midigenesis_ws (validate after T003) over: the restored tests/fixtures/r6/archive/*.mgarchive, the imported tests/fixtures/**/*.mgproj, imported MIDI/MGL song fixtures (tests/fixtures/r6/main/songs), a composed song; plus the existing checks that assert verifyGraph(true).ok(); record song, versions, findings, time in research.md R1 and fix the remark list

## Phase 2: Foundational

- [X] T002 src/cli_ws/ws_cli.cpp: `historyProblems(WorkspaceService&)` (verifyGraph(true); a read failure is one `history: <code>: <message>` line; each finding not in the remark list is `history: <code> <subject>: <detail>`)

## Phase 3: User Story 1 - validate and health (P1)

- [X] T003 [US1] cmdValidate: append historyProblems when the service opens (exit 5 via the existing `clean` rule)
- [X] T004 [US1] cmdHealth: append historyProblems to facts.problems and set integrity Problems when any (can save no, exit 5)

## Phase 4: User Story 2 - the guard (P1)

- [X] T005 [US2] Replace guardIntegrity with `guardFacts` (integrity state + problems incl. history, via WorkspaceService::open on the store) and `guardRecheck(HealthGuardedStore&, SqliteWorkspaceStore&)` that refuses `ws.health.corrupt` with the first problem, the count and the ways out (research R4); switch the six call sites

## Phase 5: Tests and docs

- [X] T006 tests/cli/ws_provider/test_mg4050_history_damage.cpp (mg_qt_tests): song made with create + two commands; plant one letter in `"base_revision"` of a revision.committed event (SQL through QSqlDatabase on the closed song, JSON still valid; the program links Qt6::Sql); validate exit 5 with the history line; health exit 5, can save no; `command` refused ws.health.corrupt naming the finding and the ways out, database bytes identical; info/history/export --revision and export --out x.mgarchive + check-archive still exit 0; the refusal says "1 problem(s) in all"; a clean song: validate 0, health 0, command writes; registered as backlog.mg_4050.ac01_validate_and_health_name_history and backlog.mg_4050.ac02_guard_refuses_history_damage in tests/cli/CMakeLists.txt
- [X] T007 docs/cli/README.md validate and health rows name the history check
- [ ] T008 Build only the targets; run the tests; plant "historyProblems not called" and "guardFacts without the history" and record the failing tests Planted faults as patches (no switch in product code, lead 2026-12-23): C:/GIT/MidiGenesis-tmp/spec-handover/planted-4050-history.patch, C:/GIT/MidiGenesis-tmp/spec-handover/planted-4050-guard.patch.

## Dependencies
T002 → T003 → T001 (survey uses validate) → T004, T005 → T006 → T008; T007 any time.
