# Tasks: mg_evidence tool skeleton (MG-906)

**Input**: specs/906-mg-906-mg-evidence-skeleton/ (spec.md, plan.md, research.md, data-model.md, contracts/evidence-cli.md)
**Tests**: requested by the spec (FR-010): `evidence.r7_skeleton`, `governance.r7_evidence_no_qt`.

## Phase 1: Setup

- [ ] T001 Create tools/evidence/CMakeLists.txt (mg_evidence_lib STATIC linking mg_core and mg_ledger_lib, mg_evidence executable, mg_apply_flags, deferred `mg_assert_qt_free(mg_evidence)`) and add `add_subdirectory(evidence)` to tools/CMakeLists.txt
- [ ] T002 Create tests/evidence/CMakeLists.txt and include it from tests/CMakeLists.txt (tests carry the `evidence` or `governance` label)

## Phase 2: Foundational

- [ ] T003 [P] Implement the Python-compatible JSON writer (forms pretty, compact, compact-ascii; Python float repr per research D2; ASCII escapes per D4; non-finite refused) in tools/evidence/pyjson.h and tools/evidence/pyjson.cpp
- [ ] T004 [P] Implement file helpers (read/write bytes, sha256 raw and CRLF-to-LF, atomic write via temporary file and rename, generic relative paths) in tools/evidence/files.h and tools/evidence/files.cpp
- [ ] T005 [P] Implement the process helper (git and programs through mgledger::runGit/runProgram, captured stdout/stderr and exit code) in tools/evidence/process.h and tools/evidence/process.cpp
- [ ] T006 Implement the command table, option parsing, the `mg.evidence.cli/1` envelope ("schema", "command", "ok", "result" | "error" {code, message}), the R6-061 exit table (0 done, 1 internal, 2 usage, 3 io, 5 validation, 7 refused), binary LF-only stdout and the error line on stderr in tools/evidence/cli.h and tools/evidence/cli.cpp, with tools/evidence/main.cpp

## Phase 3: User Story 1 - Discover the evidence commands (P1)

Independent test: `mg_evidence --help --json` twice, identical bytes, every registered command listed.

- [ ] T007 [US1] Implement `--help` (usage text), `--help --json` (result {tool, version, envelope_schema, exit_codes, commands sorted by name}) and `--version --json` (`mg_evidence/1 (MG-906)`) in tools/evidence/cli.cpp
- [ ] T008 [P] [US1] Add docs/cli/schema/evidence-envelope.schema.json and docs/cli/schema/evidence-help.schema.json

## Phase 4: User Story 2 - Canonical JSON (P1)

Independent test: `canon` on planted inputs equals hand-written expected bytes per form.

- [ ] T009 [US2] Implement `canon FILE [--form pretty|compact|compact-ascii]` (exit 3 missing file `evidence.io.read`, 5 not JSON or integer outside 64-bit `evidence.validation.json` with offset, 2 unknown form `evidence.usage.form`) in tools/evidence/canon.cpp
- [ ] T010 [P] [US2] Write planted inputs and hand-written expected files (floats, unicode and escapes, nesting, empty containers) in tests/evidence/skeleton/input/ and tests/evidence/skeleton/expected/
- [ ] T011 [US2] Write tests/evidence/skeleton/skeleton.cmake (help listing and repeat identity, version, envelope on success and on each error class, exit codes, canon per form against expected bytes, repeat identity) registered as `evidence.r7_skeleton` with pass line `r7_skeleton: OK`

## Phase 5: User Story 3 - Qt-free, network-free guard (P1)

Independent test: the guard refuses planted Qt and network targets and the real target carries the guard.

- [ ] T012 [P] [US3] Write the scratch project tests/evidence/no_qt_project/CMakeLists.txt (fake mg_core and mg_evidence, cases clean, qt, winsock) using cmake/MidiGenesisQtFreeGuard.cmake
- [ ] T013 [US3] Write tests/evidence/no_qt.cmake (real tools/evidence/CMakeLists.txt holds the deferred guard and links only mg_core and mg_ledger_lib; scratch cases: clean configures, qt and winsock refused with the chain named) registered as `governance.r7_evidence_no_qt` with pass line `r7_evidence_no_qt: OK`

## Phase 6: Polish

- [ ] T014 Build mg_evidence with the agent preset (build token) and run `ctest -R "^(evidence\.r7_skeleton|governance\.r7_evidence_no_qt)$"`; run the tooling-portable and test-honesty checks (`ctest -R "governance\.(r6_)?(tooling_portable|test_honesty)"`) and fix findings
- [ ] T015 Record the test results in specs/906-mg-906-mg-evidence-skeleton/quickstart.md evidence notes and in the implement commit message

## Dependencies

T001-T002 -> T003-T006 -> US1 (T007-T008) and US2 (T009-T011) and US3 (T012-T013, needs only T001) -> T014-T015.
Parallel: T003, T004, T005; T008 with T007; T010 with T009; T012 any time after T001.

## Implementation strategy

MVP: Phases 1-3 (a tool that lists its commands). Then US2 (the writer later features need) and US3 (the guard proof).
