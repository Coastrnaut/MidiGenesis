# Tasks: validate, health and the write guard report damage in the history graph (MG-4050)

**Tests**: required (each AC on the command line with its planted fault).

## Phase 1: Survey (before the code is final)

- [X] T001 Survey with the built midigenesis_ws (validate after T003) over: the restored tests/fixtures/r6/archive/*.mgarchive, the imported tests/fixtures/**/*.mgproj, imported MIDI/MGL song fixtures (tests/fixtures/r6/main/songs), a composed song; plus the existing checks that assert verifyGraph(true).ok(); record song, versions, findings, time in research.md R1 and fix the remark list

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
- [X] T008 Build only the targets; run the tests; plant "historyProblems not called" and "guardFacts without the history" and record the failing tests Planted faults as patches (no switch in product code, lead 2026-12-23): C:/GIT/MidiGenesis-tmp/spec-handover/planted-4050-history.patch, C:/GIT/MidiGenesis-tmp/spec-handover/planted-4050-guard.patch.

## Dependencies
T002 → T003 → T001 (survey uses validate) → T004, T005 → T006 → T008; T007 any time.

## Phase 6: Second reading (2026-12-23, round3-read-i2.md)

- [X] T009 src/cli_ws/studio_host.cpp openStudioProject runs recheckForWrite (integrity plus ws::historyProblems, now in src/workspace/damage_context.cpp) once at the opening for writes; tests/cli/ws_provider/test_mg4050_history_damage.cpp slot studioWriteRefused (backlog.mg_4050.fr003_studio_command): `studio branch create --project` on the planted song refused ws.health.corrupt with the history line and the ways out, database bytes identical, a clean song written; planted-4050-studio-integrity-only.patch makes it fail, per FR-003 (done: passes in spec6-logs/history-damage/hd-r2-ids.log; planted-4050-studio-integrity-only fails it, spec6-logs/history-damage/hd-plantC.log; planted-4050-history and planted-4050-guard fail it too, hd-plantD.log, hd-plantE.log)
- [X] T010 Survey again with this build over every committed song fixture: both archives, both .mgproj files, all 24 MGL songs of tests/fixtures/r6/main/songs (T001 covered main-01..05 only) and a created song; table in research.md R1, per FR-005 and SC-002 (done: 29 of 29 songs exit 0, no history finding; spec6-logs/history-damage/survey4050-r2.out)
- [X] T011 docs/cli/README.md: the short table's `validate DIR` and `health DIR` rows (T007 changed only the long table) name the history check, per FR-001 and FR-002 (done: docs/cli/README.md:2917 and :2929 name the history check)
- T006 note (2026-12-23): its text says check-archive "still exits 0"; the test rightly expects check-archive to name the damaged commit record in its own report (exit 5), and never the guard's refusal.
- Open, not in this branch: the studio window's history check, in MG-4049's own check at the merge (spec Assumptions; patch mg4050-window-history-check.patch in spec-handover).

## Phase 7: Reader W (2026-12-23, rechecks/read-w-studio.md)

- [X] T012 src/cli_ws/ws_cli.cpp cmdHealth: a failed WorkspaceService::open is a problem (`history: CODE: the history cannot be read (...)`), never ok; tests/cli/ws_provider/test_mg4050_history_damage.cpp slot healthHistoryUnreadable (backlog.mg_4050.fr002_health_history_unreadable): a song record with a creation time that is no time; planted-4050-health-unopened.patch makes it fail, per FR-002 and the edge case "the history cannot be read at all" (2026-12-24, group 2: code at ws_cli.cpp:1157-1159; the four backlog.mg_4050.* tests passed, C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log; the plant turned only fr002_health_history_unreadable red, spec-handover/MG-4050-plants-run-2026-12-24/)
- [X] T013 spec FR-004 "the first problem"; Assumptions name MG-4384 (the MCP server writes into a damaged song); CHK017 public page (open) (2026-12-24, group 2, by reading: spec.md:87 FR-004 names the first problem, spec.md:120 names MG-4384; CHK017 is the reader's)

## Phase 8: Convergence

- [x] T014 Register a gate test that runs validate and a writing command over the committed song fixtures and expects no history problem and no refusal, per FR-005 and SC-002 (partial) (ticked 2026-12-26 from the log: backlog.mg_4050.fr005_fixtures_stay_healthy "Passed", #3398, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log: validate and a writing command over the 28 committed songs; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T015 Make validate name an unreadable history as `history: CODE: the history cannot be read (...)` and test it, per the edge case "the history cannot be read at all" (partial) (ticked 2026-12-26 from the log: backlog.mg_4050.fr001_validate_history_unreadable "Passed", #3397, and backlog.mg_4050.window_history_unreadable "Passed", #2207, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T016 Hidden damage never passes as sound (research R305, JPEND XPP): WorkspaceService::verifyGraph reports every error of a version's records (not only ws.service.metadata), a graph that can't be loaded and an unreadable creation record (src/workspace/service.cpp); test backlog.mg_4050.t016_event_id_damage_named (tests/cli/ws_provider/test_mg4050_history_damage.cpp eventIdDamageNamed): one character further on in an older version's event id, alone and with base_revision, gives validate and health exit 5; plant: leave out the comparison of the record id with the version id in revisionMetadata -> red (first built 2026-12-26: reporting every error was not enough, nothing compared the id) (ticked 2026-12-26 from the logs: green, backlog.mg_4050.t016_event_id_damage_named "Passed", #3399, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; red with the plant, the integration check t4.log:576-584 at ebd9634e53, before the id comparison of d12221a99e: "Test #3399: backlog.mg_4050.t016_event_id_damage_named ...***Failed", "FAIL!  : TestMg4050HistoryDamage::eventIdDamageNamed() 'v.code == 5 && mentionsHistory(v.out)' returned FALSE", output "no problems found"; confirmed by the outside closeout read of 2026-12-26, section B)

## Gate 4c review (2026-12-25)

- T014 and T015 open: no gate test over the committed song fixtures and no validate wording for an unreadable history are built (converge gaps); the four backlog.mg_4050.* tests passed in gate 4c. MG-4114 waits on this id.
- [x] T017 Judge 2026-12-26: a store that is busy, locked, unreadable right now or without permission (ws.store.busy, ws.store.locked, ws.store.io, ws.store.permission) is passed on as "can't be checked now", also when the history itself can't be loaded (src/workspace/service.cpp checkNotNow); case at the end of revision_graph_residuals_check ac02 (failing subject reads give ws.store.io, no finding; backlog.mg2473.ac02 passed in gate 8, #4727). Not in this id: a store busy only once, and validate printing a busy store as a problem, go to MG-5209 (reworded 2026-12-26 as the closeout read asked; open for the reader's second look) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look"; from the log: backlog.mg2473.ac02 "Passed", gate 8 #4727; service.cpp:1153-1155, 1168, 1176, 1218; the rest is MG-5209's)
