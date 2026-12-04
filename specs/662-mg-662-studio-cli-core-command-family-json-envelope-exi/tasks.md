# Tasks: Studio CLI core - command family, JSON envelope, exit codes, dry run (MG-662, R6-061)

**Input**: spec.md, plan.md, data-model.md, contracts/studio-cli.md, research.md, quickstart.md
**Tests**: required (test-first). Each named test is written before the code it guards and fails until then.
Paths are relative to the slot root `C:\GIT\MidiGenesis\.claude\worktrees\slot-6`.

## Phase 1: Setup

- [X] T001 Run `cmake --preset windows-msvc` in the slot before the first build (CMake changes later need a re-run)
- [X] T002 Create the folders docs/cli/schema/ and tests/cli/studio/core/

## Phase 2: Foundational (blocking)

- [X] T003 Write the envelope schema docs/cli/schema/studio-envelope.schema.json (keywords: type, required, properties, additionalProperties, const, enum, items; response fields schema const `mg.studio.cli/1`, command string|null, ok boolean, result object, error {code,message}, revision string|null, content_hash string|null, warnings array of strings, dry_run boolean)
- [X] T004 Declare the studio API in src/cli/studio_core.h: exit-code enum 0-10, exitTable/legacyExitTable/workspaceExitTable rows {code,key,meaning}, exitCodeFor, studioErrorCodes, Host (program name, optional project opener), CommandRow (name, summary, writes predicate, needsPersistentStore, exitCodes, handler), Registry (add, find, validate), builtinRegistry, run()
- [X] T005 Add src/cli/studio_sources.cmake (glob src/cli/studio_*.cpp excluding studio_core_host_main.cpp) and declare mg_studio_cli (links mg_core mg_mcp; allowlist `^(mg_core|mg_mcp)$`) and midigenesis_studio_core (links exactly mg_studio_cli mg_core) outside the Qt block in src/CMakeLists.txt (the allowlists keep every network and Qt library out: FR-014 offline, FR-012)
- [X] T006 Add the test program skeleton tests/cli/studio/core/studio_core_check.cpp (MG_TEST_MAIN_ARGS r6_studio_core_check with modes envelope, exit_codes, dry_run, core_host, exit_table, a minimal schema validator) and register the five core.* tests in tests/core/CMakeLists.txt with PASS_REGULAR_EXPRESSION `r6_studio_core_check: OK`

## Phase 3: User Story 1 - envelope and one exit-code table (P1)

**Goal**: every studio response is one schema-valid envelope; exit codes come from one table.
**Independent test**: core.r6_studio_envelope, core.r6_studio_exit_codes, core.r6_exit_table_unified.

- [X] T007 [US1] Test core.r6_studio_envelope in tests/cli/studio/core/studio_core_check.cpp: info ok, unknown command (exit 2), malformed request (exit 4), schema mismatch (exit 4), non-object params (exit 4) all validate against docs/cli/schema/studio-envelope.schema.json; stdout parses as exactly one document; diagnostics only on stderr
- [X] T008 [US1] Test core.r6_studio_exit_codes in tests/cli/studio/core/studio_core_check.cpp: builtin registry validates; a row declaring 11 fails with studio.registry.exit_code; a row without 0/1/2 fails; every studioErrorCodes() entry maps to its documented code; golden workspace codes keep their previous numbers; a sweep of codes always maps into the table; a throwing handler gives exit 1 studio.internal; a verdict handler gives exit 0 with result.outcome; observed exits of the builtin commands lie within their declarations
- [X] T009 [US1] Test core.r6_exit_table_unified in tests/cli/studio/core/studio_core_check.cpp: parse the exit-code table of docs/cli/studio-cli.md and compare with the three code tables; a number with two meaning keys across binaries fails; every studio error-code row of the doc maps through exitCodeFor to its documented code
- [X] T010 [US1] Implement exit tables, exitCodeFor (moved verbatim from src/cli_ws/ws_cli.cpp plus studio codes), Registry and validate in src/cli/studio_core.cpp
- [X] T011 [US1] Implement run(): argument parsing, request building (`--request FILE|-` bound 1 MiB, `--params`, command words), envelope output (sorted keys, indent 1), error mapping and exception -> studio.internal in src/cli/studio_core.cpp
- [X] T012 [US1] Implement the commands info, snapshot (with `--out` mid|json|mgproj, refusal of existing output without `--overwrite` as studio.output.exists exit 7, missing parent folder exit 3) and do (executeCommand with hostActor(Host::Cli)) in src/cli/studio_commands.cpp; base_revision check (ws.service.stale exit 7)
- [X] T013 [US1] Make mg::wscli::exitCodeFor delegate to the studio mapping in src/cli_ws/ws_cli.cpp
- [X] T014 [US1] Write docs/cli/studio-cli.md: usage, envelope, one exit-code table for midigenesis, midigenesis_ws and the studio family, studio error-code table, determinism, dry run, hosts, offline rule (FR-014: zero outbound connections, no provider contact, 0 USD)

## Phase 4: User Story 2 - dry run and deterministic output (P1)

**Goal**: dry runs change nothing; same clock and seed give identical bytes.
**Independent test**: core.r6_studio_dry_run, cli.r6_studio_core, cli.r6_studio_deterministic.

- [X] T015 [US2] Test core.r6_studio_dry_run in tests/cli/studio/core/studio_core_check.cpp: input file bytes unchanged; `snapshot --out --dry-run` creates no file and reports written=false; dry and real exit codes equal for ok, existing-output (7) and unknown workspace command (4) cases; a test host's project opener receives dryRun=true and write=true for `do branch.create --dry-run`
- [X] T016 [US2] Test cli.r6_studio_core in tests/cli/studio/core/studio_cli_check.py (mode `core`): temp project via `midigenesis_ws create`; info/snapshot/do envelopes validate; `do branch.create --dry-run` leaves every project file sha256 identical and the real run creates the branch; stale base_revision exit 7; existing output exit 7; unknown command exit 2; register in tests/cli/CMakeLists.txt
- [X] T017 [US2] Test cli.r6_studio_deterministic in tests/cli/studio/core/studio_cli_check.py (mode `deterministic`): two runs per host with the same `--clock`/`--seed` on the fixture: identical stdout and JSON output files; two read runs on one project identical; invalid `--clock` and `--seed` exit 2 and write nothing; write the transcript r6_studio_deterministic.txt; register in tests/cli/CMakeLists.txt
- [X] T018 [US2] Implement `--clock`/`--seed` (fixed service clock and id-generator clock, splitmix64 random source) and `--input` loading (readLegacy + importLegacy into MemoryWorkspaceStore) and dry-run output suppression in src/cli/studio_core.cpp
- [X] T019 [US2] Implement the persistent host in src/cli_ws/studio_host.cpp (read-only open, lock + health guard for writes, dry-run scratch snapshot outside the project) and route `studio` from src/cli_ws/ws_cli.cpp; add studio_host.cpp, the mg_studio_cli link and the allowlist `mg_ws_cli:^(mg_core|mg_workspace_qt|mg_studio_cli)$` in src/cli_ws/CMakeLists.txt

## Phase 5: User Story 3 - Qt-free host (P2)

**Goal**: the same table runs in midigenesis_studio_core with identical bytes.
**Independent test**: core.r6_studio_core_host, cli.r6_studio_core_host_parity.

- [X] T020 [US3] Test core.r6_studio_core_host in tests/cli/studio/core/studio_core_check.cpp: a host without project opener refuses `--project` and a needsPersistentStore row with exit 7 studio.host.no_persistent_store; `snapshot --out x.mid` on the fixture writes a parseable SMF
- [X] T021 [US3] Test cli.r6_studio_core_host_parity in tests/cli/studio/core/studio_cli_check.py (mode `parity`): the realise command through both executables gives identical stdout and SMF; `midigenesis_studio_core --version --json` has the R6-003 fields (compiler, fpMode, buildType, engineVersion, sourceCommit, qt) and is byte-identical to the `--version --json` line of midigenesis_ws of the same tree; register in tests/cli/CMakeLists.txt
- [X] T022 [US3] Implement src/cli/studio_core_host_main.cpp (UTF-8 arguments, binary stdout, `--version [--json]` via mg::thisBuild(), otherwise run() with no project opener)

## Phase 6: User Story 4 - start without Qt on PATH (P3)

**Goal**: workspace tools start from a clean PATH.
**Independent test**: cli.r6_ws_starts_without_qt_path.

- [X] T023 [US4] Test cli.r6_ws_starts_without_qt_path in tests/cli/studio/core/qt_path_test.cmake: strip every PATH entry holding Qt6Core.dll, unset QT_PLUGIN_PATH, run both executables with `--version --json`, require exit 0; when deployment is off print the message naming the Qt bin folder and fail; register in tests/cli/CMakeLists.txt
- [X] T024 [US4] Add the windeployqt deployment (per-configuration stamp, one invocation for midigenesis_ws and midigenesis_ws_mcp, target mg_ws_qt_deploy in ALL, warning naming the Qt bin folder when the tool is missing) in src/cli_ws/CMakeLists.txt

## Phase 7: Polish and evidence

- [X] T025 Re-run `cmake --preset windows-msvc`, build windows-msvc-release (below normal, -j 8); write the link lists and configure check output to .autonomy/evidence/MG-662/studio-core-link-check.txt
- [X] T026 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_envelope|core\.r6_studio_exit_codes|core\.r6_studio_dry_run|cli\.r6_studio_core|cli\.r6_studio_deterministic|core\.r6_studio_core_host|cli\.r6_studio_core_host_parity|cli\.r6_ws_starts_without_qt_path|core\.r6_exit_table_unified)"` reports Total Tests: 9
- [X] T027 Run the named tests in windows-msvc-release (R6RX escaped) and governance/docs tests
- [ ] T028 Core-release build and tests: skipped in the slot (B6, gate covers); record as such
- [ ] T029 Merge main (commit at once), rebuild Release, run the full Release ctest (-j 8, below normal); rerun load-related timeouts alone
- [ ] T030 Write evidence under .autonomy/evidence/MG-662/ (command, exit code, log sha256, revision; deterministic transcript)
- [ ] T031 Confirm `grep -c "\- \[ \]" specs/662-mg-662-studio-cli-core-command-family-json-envelope-exi/checklists/*.md` prints 0 per file
- [ ] T032 Final P9 report

## Dependencies

Setup -> Foundational -> US1 -> US2 (needs run()) -> US3 (needs run()) ; US4 independent after Foundational. Polish last.

## Parallel opportunities

T003 and T004 [different files]; T023/T024 can proceed alongside US2/US3 (disjoint files). Tests in one file are sequential.

## Implementation strategy

MVP = US1 (envelope, table, info/snapshot/do in memory). Then dry run/determinism, the Qt-free host main, deployment.
