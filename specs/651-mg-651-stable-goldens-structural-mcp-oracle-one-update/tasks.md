# Tasks: Stable goldens: structural MCP oracle, one update path, pin classes

**Input**: Design documents from `specs/651-mg-651-stable-goldens-structural-mcp-oracle-one-update/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**Tests**: required (preamble S5, constitution V); each test task is written first and must fail before the task it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Create `tests/r6/goldens/` with `goldens_tests.cmake` (the single include block registering the five `governance.r6_*` tests with `${Python3_EXECUTABLE} -I`, `PASS_REGULAR_EXPRESSION "<name>: OK"`, cmake path passed as `--cmake ${CMAKE_COMMAND}`) and add one `include(r6/goldens/goldens_tests.cmake)` line to `tests/CMakeLists.txt` (FR-015)
- [ ] T002 [P] Create the planted registry `tests/r6/goldens/planted_registry.json` (3 tools with name, title, description, inputSchema, outputSchema, annotations, `_meta`) and the planted stdio server `tests/r6/goldens/fake_mcp_server.py` (answers initialize, server/discover, tools/list from `--registry`, resources/list embedding hashes from `--model-ref-sha`/`--schema-sha`, ping; logs to stderr; `python -I`)

## Phase 2: Foundational

- [ ] T003 Add shared helpers to `tests/r6/goldens/goldens_common.py` (repo root discovery, temp dirs, running a command with captured output, sha256 of files, planted git repo creation) used by all five tests

## Phase 3: User Story 1 - A tool addition changes one golden line (P1) MVP

**Goal**: structural MCP interop oracle. **Independent test**: `governance.r6_mcp_interop_structural`.

- [ ] T004 [US1] Write `tests/r6/goldens/test_mcp_interop_structural.py` covering US1 scenarios 1-4: write goldens from the planted registry via the CMake script write mode, add a tool -> exactly 1 changed line across all golden files, edit a description -> exactly 1 changed line, compare mode passes for matching output and fails for a missing tool, an unknown tool, a changed schema, a missing `jsonrpc`, both result and error, an extra response line; masked `@MODEL_REF_SHA@`/`@SCHEMA_SHA@` pass when equal to the planted header and fail when different; prints `governance.r6_mcp_interop_structural: OK` (fails before T005)
- [ ] T005 [US1] Extend `tests/cmake/mcp_stdio_test.cmake` with `HEADER_DIR` masking, tools-line detection, per-tool digest (SHA-256 of the whitespace-free `string(JSON GET)` serialisation), `TOOLS_CATALOG` compare with added/removed/changed names, `string(JSON EQUAL)` for tools lines, byte-exact other lines, and write mode `WRITE_EXPECTED`/`WRITE_TOOLS` (contracts/structural-golden.md)
- [ ] T006 [US1] Pass `-DTOOLS_CATALOG=${_mcp_interop}/tools.catalog.txt -DHEADER_DIR=${PROJECT_SOURCE_DIR}/include` to `mcp.stdio_legacy`, `mcp.stdio_modern`, `mcp.stdio_resources`, `mcp.stdio_noise` in `tests/CMakeLists.txt` (red until T007 converts the goldens)

## Phase 4: User Story 3 - One update path (P2)

**Goal**: `scripts/update_goldens.py`. **Independent test**: `governance.r6_update_goldens_report`.

- [ ] T007 [US3] Write `tests/r6/goldens/test_update_goldens.py` covering US3 scenarios 1-5 on a planted git repository with a planted build directory and `--mcp-server` pointing at the planted server: no reason / empty reason -> exit 2 nothing written; dirty tree -> exit 2 naming paths; binary older than a tracked `src/` file -> exit 2 naming the binary; with reason -> exit 0 and report fields `reason`, `revision`, `classes`, `files[].old_sha256/new_sha256/changed_lines/tools_added/tools_removed/tools_changed`; unknown class -> exit 2 listing classes (fails before T008)
- [ ] T008 [US3] Implement `scripts/update_goldens.py` (contracts/update-goldens-cli.md): argument parsing, refusals, classes `mcp` (CMake write mode per session legacy/modern/resources/noise, catalogue equality, copy changed files), `regression` (check, repin only on failure), `journeys` (`--write-oracles`), `pins` (manifest regeneration; see US4), JSON report, last-line verdicts
- [ ] T009 [US3] Run `python -I scripts/update_goldens.py --class mcp --reason "MG-651: structural MCP goldens"` on a clean committed tree after a fresh Release build to convert `tests/fixtures/mcp/interop/*.expected.jsonl` and create `tests/fixtures/mcp/interop/tools.catalog.txt`; copy the report to `.autonomy/evidence/MG-651/goldens-report.json`; commit with `Re-pin-cause: MG-651`
- [ ] T010 [US3] Replace `tests/scripts/mcp_refresh_goldens.py` with a shim that forwards to `scripts/update_goldens.py --class mcp` (requires `--reason`)

## Phase 5: User Story 2 - A model-reference edit changes one checked-in hash (P1)

**Goal**: single source for the header hashes. **Independent test**: `governance.r6_model_ref_single_source`.

- [ ] T011 [US2] Write `tests/r6/goldens/test_model_ref_single_source.py` covering US2 scenarios 1-4: literal values of `kModelReferenceSha256` and `kMglSchemaSha256` occur in exactly one tracked file under `tests/`, `include/`, `src/`; MCP goldens carry the tokens; `songwriter_guide_check.cpp` pins the masked composition; a planted header edit needs exactly 1 file changed; a planted copying fixture fails naming the file (fails before T012)
- [ ] T012 [US2] Change `tests/core_standalone/songwriter_guide_check.cpp` so `kComposedPins` pin `sha256` of the composed prompt with `mgl::modelReference()` replaced by `@MODEL_REFERENCE@`; keep the composition-order check; move previous full-text pins to the comment block; rebuild and record the new pin values from the test output (Re-pin-cause: MG-651)

## Phase 6: User Story 4 - Pin classes (P2)

**Goal**: `tests/fixtures/pins-manifest.json` and `--check-pins`. **Independent test**: `governance.r6_pin_manifest`.

- [ ] T013 [US4] Write `tests/r6/goldens/test_pin_manifest.py` covering US4 scenarios 1-5 and US6 scenario 3: real tree passes; planted in-place determinism change fails naming file and value; planted new version (library_v4 with reason; corpus pin keeping the previous value) passes after manifest regeneration; unlisted literal and behaviour without property check fail; paper-critical files are `determinism` (fails before T014)
- [ ] T014 [US4] Implement `--check-pins` and the `pins` class in `scripts/update_goldens.py` (contracts/pins-manifest.md; classes `determinism`|`behaviour`|`input`; `count` >= 1; determinism `values` sorted unique; behaviour `property_check` {`test`, `what`} with the test registered in `tests/**/CMakeLists.txt` or `tests/**/*.cmake`)
- [ ] T015 [US4] Create `tests/fixtures/pins-manifest.json` with rules and a classified entry for every file with SHA-256 literals under `tests/` and `include/` (determinism: library_v*.txt, corpus.json, oracle.json, pre_repair.json and source pins of fixed-input byte output; behaviour with property checks; input with why)

## Phase 7: User Story 5 - Every re-pin states its cause (P3)

**Goal**: `scripts/repin_cause_check.py`. **Independent test**: `governance.r6_repin_cause`.

- [ ] T016 [US5] Write `tests/r6/goldens/test_repin_cause.py` covering US5 scenarios 1-5 in a planted git repository: cause-less fixture-only commit -> exit 1 naming commit and file; fixture + `src/` change accepted; `Re-pin-cause: MG-651` and a sha accepted; `Re-pin-cause:` empty rejected; added `reason` line accepted; added files, deleted files and merge commits are not events; strict hex-only test-source change is an event (fails before T017)
- [ ] T017 [US5] Implement `scripts/repin_cause_check.py` (contracts/repin-cause-cli.md)

## Phase 8: User Story 6 - Determinism pins stay exact (P1)

- [ ] T018 [US6] Record SHA-256 of `tests/fixtures/regression/library_v1.txt`..`v3.txt`, `tests/fixtures/mgl/corpus/corpus.json`, `tests/fixtures/mgl/compile/oracle.json` on main and on the branch in `.autonomy/evidence/MG-651/goldens-report.json` (`determinism_fixtures`, equal) and run `cli.mgl_compile_deterministic_midi`, `cli.mgl_compile_deterministic_project`, `cli.mgl_corpus_reproduce`, `cli.reproduce`, `core.regression_library`

## Phase 9: Polish and verification

- [ ] T019 Re-run `cmake --preset windows-msvc` (CMake files changed); test-count check `ctest --preset windows-msvc-release -N -R "<rx>"` gives Total Tests: 10
- [ ] T020 Run the ten named tests plus `^mcp\.stdio_` and `songwriter_guide` in windows-msvc-release (belownormal, -j 8)
- [ ] T021 Core-release build and tests: skipped (B6, the lead's gate covers); note in evidence
- [ ] T022 `python -I scripts/repin_cause_check.py --range main..HEAD` exits 0 on the branch
- [ ] T023 Merge main (commit at once), Release build, full `ctest --preset windows-msvc-release -j 8`, rerun load timeouts alone
- [ ] T024 Write `.autonomy/evidence/MG-651/README.md` (commands, exit codes, log sha256, revision)
- [ ] T025 Confirm `grep -c "\- \[ \]" specs/651-mg-651-stable-goldens-structural-mcp-oracle-one-update/checklists/*.md` prints 0 per file; final P9 report

## Dependencies

- T001-T003 before all stories. US1 (T004-T006) before US3's conversion T009 (write mode). US3 T008 before T009, T010, T014.
- US2 T011 needs T009 (tokens in goldens) to pass; T012 independent of US1.
- US4 needs T008 (script) and should run after T009 and T012 (final literal counts).
- US5 independent of others (own script). US6 last.

## Parallel examples

- T002 with T003; T016-T017 (US5) in parallel with US1-US4 work (disjoint files); T011 with T013 (test files).

## Implementation strategy

MVP = US1 + US3 conversion (removes the main churn). Then US2, US4, US5, US6 verification.
