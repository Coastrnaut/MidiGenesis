# Tasks: A damage message names the version and its date

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/damage-message.md, quickstart.md
**Tests**: required (SC-004: a test on the person's way for each place, each with a planted fault).

## Phase 1: Setup

- [X] T001 Register the new source src/workspace/damage_context.cpp in the mg_core workspace library (done by the existing source glob of src/workspace; a configure is needed)

## Phase 2: Foundational (blocks every story)

- [X] T002 Add `versionNamesOf(StoreReader&, const WorkspaceId&)` to include/midigenesis/workspace/service.h, defined in src/workspace/service.cpp over the existing `activeNames` fold (no change to activeNames)
- [X] T003 Write include/midigenesis/workspace/damage_context.h and src/workspace/damage_context.cpp: `isDamageCode` (codes starting `ws.blob.` or `ws.envelope.`), `firstContentHash` (first 64-hex word), `DamageIndex::build(WorkspaceStore&)` (one reader snapshot: walk every branch head through all parents once, collecting each version and its names) and `DamageIndex::context(hash)`; a version uses the hash when it is its envelopeHash, scoreHash, planHash, constraintHash or lockHash; newest = highest `sequence`; names from versionNamesOf; parts in the order version record, music, plan, intent constraints, locks); `damageContext(store, hash)` = build + context, `damageWords` (exact words of data-model.md: "version #<seq> (<rev id>) of <YYYY-MM-DD HH:MM:SS> UTC[, named '<a>'[, '<b>']], its <part>"; "; <n> versions use it (newest named)" when n > 1; "no version uses it"; "the versions using it could not be listed"), `withDamageContext(WorkspaceStore&, code, message)` (returns message + "; " + words when isDamageCode and a hash is present, else the message unchanged). Qt-free, read only.

## Phase 3: User Story 1 - the message says which version is hurt (P1)

**Independent test**: one changed byte in an object used by one named version; command line, studio command and studio window name it.

- [X] T004 [US1] src/cli_ws/ws_cli.cpp: `Ctx` gains `dir`; the dispatcher sets it to the song directory argument; `refuse()` appends the words through `withDamageContext` on a read-only store open (`openReadOnly`) when `isDamageCode(e.code)`; exit computed before, unchanged; when the read-only open fails (the first argument is not a song, I1) the message stays unchanged
- [X] T005 [US1] src/cli_ws/ws_cli.cpp: `validate` and `health` build one DamageIndex per report (C1) and append the words to each problem line starting `ws.blob.` (store already open)
- [X] T006 [US1] src/cli/studio/studio_core.cpp: `fail` appends the words when a project store is open (pointer set after `host.openProject`); code and exit unchanged
- [X] T007 [US1] src/gui/document.cpp `attachWorkspace`: errors after the store opens pass through `withDamageContext(*link->store, ...)`
- [X] T008 [P] [US1] tests/cli/ws_provider/test_mg4114_damage_cli.cpp (mg_qt_tests): plant one changed byte in the score blob of a named version via QSqlDatabase; `validate` line and an `export --revision` refusal carry code, hash, "version #", the date, "named '", "its music"; exit 5 both before and after (AC-3); registered backlog.mg_4114.ac01_command_line and backlog.mg_4114.ac03_codes_and_exits in tests/cli/CMakeLists.txt
- [X] T009 [P] [US1] tests/cli/ws_provider/test_mg4114_damage_cli.cpp slot studioCommandNamesVersion (one file with T008; mg_qt_tests): the `studio` command on `--project` over the planted song; error message carries the words, code unchanged; registered backlog.mg_4114.ac01_studio_command
- [X] T010 [P] [US1] tests/gui/test_damage_names_version.cpp (mg_studio_tests): the studio window opens the planted song; the shown failure text carries the words; registered backlog.mg_4114.ac01_studio_window in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - several versions share the object (P2)

- [X] T011 [US2] tests/core_standalone/damage_context_check.cpp (mg_core_tests, MemoryWorkspaceStore `corruptBlobForTest`): 3 versions share the music, newest named with count 3; an unused hash gives "no version uses it"; a non-damage code leaves the message unchanged; nothing written (event count and max sequence equal before and after); a damaged version record gives "its whole version record" (U1); a context with listed = false gives "the versions using it could not be listed" (U2); registered core.damage_context and backlog.mg_4114.ac02_newest_and_count in tests/core/CMakeLists.txt

## Phase 5: Polish

- [X] T012 docs/cli/README.md: validate/health and refusals name the version beside the hash
- [X] T013 Build the targets, run `^(backlog\.mg_4114\..*|core\.damage_context)$`, then plant "hash only" (withDamageContext returns the message) and see every test fail Planted faults as patches (no switch in product code, lead 2026-12-23): C:/GIT/MidiGenesis-tmp/spec-handover/planted-4114-hash-only.patch.

## Dependencies

T001 → T002 → T003 → T004..T007 → T008..T011 → T012 → T013. T008, T009, T010 run in parallel (different files).

## Strategy

MVP is US1 on the command line (T001-T005, T008); then the studio command, the window, US2 and the polish.

## Phase 6: Convergence

- [X] T014 tests/core_standalone/damage_context_check.cpp: a version without a name, the only one using the damaged music, gives "version #N (rev_...) of <date> UTC, its music" with no name part and no count, per the edge case "A version without a name: no name part; never an invented label" (partial)

## Phase 7: Second reading (2026-12-23, round3-read-i2.md)

- [X] T015 tests/cli/ws_provider/test_mg4114_damage_cli.cpp slot mcpServerNamesVersion (backlog.mg_4114.ac01_mcp): the real `midigenesis_ws_mcp --workspace DIR` on the planted song, song.read refused with the code, the hash and the words; the words added in src/mcp/tools/song_workspace_tools.cpp (named); planted-4114-mcp-hash-only.patch makes it fail, per AC-1 (MCP) and FR-001 (done: passes in spec6-logs/history-damage/hd-r2-ids.log and hd-r2-ids-restore.log; planted-4114-mcp-hash-only fails it, spec6-logs/history-damage/hd-plantC.log)
- [X] T016 tests/cli/ws_provider/test_mg4114_damage_cli.cpp slot commandRouteNamesVersion (backlog.mg_4114.fr001_command_route): `midigenesis_ws command` with snapshot.read on the planted song answers with the words; src/cli_ws/ws_cli.cpp cmdCommand adds them; `album` sets the song folder so its refusals add them too (album records are events, so no album command today reads a stored object that can be damaged: by reading), per FR-001 (done: passes in spec6-logs/history-damage/hd-r2-ids.log; planted-4114-command-hash-only fails it, spec6-logs/history-damage/hd-plantC.log)
- [X] T017 src/workspace/damage_context.cpp: a version the history names but the store does not hold makes the list incomplete ("the versions using it could not be listed") instead of a possibly false "no version uses it", per the edge case "The versions cannot be listed" and US2 scenario 2 (done: core.damage_context with a reader that hides one version, spec6-logs/history-damage/hd-t017.log; planted-4114-missing-version-skipped fails it at line 170, spec6-logs/history-damage/hd-plantF.log)

## Phase 8: Reader W (2026-12-23, rechecks/read-w-studio.md)

- [X] T018 (2026-12-24, group 2, by reading: spec, plan, quickstart and contract already say it, see the note below; converge.md gets the current lines in its 2026-12-24 section) Spec FR-001, SC-001 and Assumptions: the studio part covers opening a song only; restore, compare and branch switch are MG-4386 (reserved, the lead's decision); "its whole version record" everywhere; the MCP place named as the song tools of midigenesis_ws_mcp --workspace DIR in the contract, quickstart and analysis; converge.md names ws_cli.cpp:178 for nameDamageLines; CHK001, CHK010 and the acceptance-criteria box reopened for the reader; CHK019 public page (open). No code change.

## Phase 9: After the merge with MG-4036 (2026-12-23)

- [X] T019 (2026-12-24, group 2: mcp_main.cpp:288-307; backlog.mg_4114.ac01_mcp, ac01_mcp_confirmed and cli.ws_mcp_send_rights_live passed, group-logs/g2/test-final.log; plant g2-server-hash-only red in ac01_mcp only, converge.md) src/cli_ws/mcp_main.cpp: both refusals of the server because of a version that cannot be read (at the start and before a request) end with the damaged version in the words of FR-001; backlog.mg_4114.ac01_mcp checks the refusal at the start without --send-rights-confirmed (exit 2, nothing on the output), ac01_mcp_confirmed song.read with it, ws_mcp_send_rights_live case E the later refusal (written, one-file checks only; open until the build has run them)

Note (2026-12-23, group 2): T018 read against the spec: FR-001, SC-001 and Assumptions already say "opening a song only" and
name MG-4386; "its whole version record" and the MCP place (`midigenesis_ws_mcp --workspace DIR`) are in spec, plan,
quickstart, research, contract and converge.md. CHK001, CHK010, CHK019 and the requirements box "All functional requirements
have clear acceptance criteria" reopened for the reader. converge.md's line numbers are out of date (nameDamageLines lives at
src/workspace/damage_context.cpp:124; calls at src/cli_ws/ws_cli.cpp:630, :1118, :1169); the 5b converge table replaces it
after the build. T019 is written in src/cli_ws/mcp_main.cpp:262-323 (damageText); both boxes stay open until the joint run.
