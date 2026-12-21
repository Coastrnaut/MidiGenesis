# Tasks: DAW sandbox and writer receipt (MG-1156)

**Input**: plan.md, data-model.md, contracts/sandbox-receipt.md, research.md, spec.md
**Tests**: required by the spec (FR-005, FR-008, FR-015, SC-001..SC-005).

## Phase 1: Setup

- [X] T001 Register the tests in `tests/repo_check/batches/mg-1156.cmake` (`daw.sandbox_receipt` with the root from the cache variable `MG_DAW_SANDBOX_ROOT`, `SKIP_RETURN_CODE 77`; `daw.sandbox_receipt_planted` as `--self-test`) and `daw.rp218_fixtures` in `tests/daw/CMakeLists.txt`

## Phase 2: Foundational

- [X] T002 In `tools/daw/reaper_import_check.lua` read an optional third job column (the input's sha256, 64 lower-case hex) and write it as `input_sha256` in that job's report; in `cmake/owner/reaper_import.cmake` add `-DCFGFILE=<file>` (passed to REAPER as `-cfgfile <file>` before `-nosplash`) and accept the third job column unchanged

## Phase 3: User Story 1 - A receipt for every automated host run (P1)

**Independent test**: a planted complete receipt passes `daw.sandbox_receipt_planted`.

- [X] T003 [US1] Write `cmake/owner/reaper_sandbox.cmake`: REAPER only from `-DREAPER` (missing setting or file: NOT RUN, exit 4, nothing written), `-DINPUTS=<folder of .mid>`, `-DSANDBOX_ROOT`; a new run folder `<YYYYMMDD-HHMMSS EST>-<first 8 hex of the first input's sha256>` (an existing one is refused); copy inputs to `inputs/`, write an empty scratch `config/reaper.ini`, jobs with the input sha256, run `reaper_import.cmake` with `CFGFILE`, TIMEOUT at most 300
- [X] T004 [US1] In the same script write `receipt.json` (`mg.daw.sandbox-receipt/1`: `host {version, exe_sha256}`, `script_sha256`, `inputs [{name, sha256}]`, `outputs [{name, sha256, role}]`, `time_est`, `status` `ok` | `timeout` | `error`; names relative to the run folder); exit 0 only for `ok`

## Phase 4: User Story 2 - Writer and host are never confused (P1)

**Independent test**: a planted writer output under the host role is rejected.

- [X] T005 [US2] Write `tools/repo_check/checks/daw_sandbox.cpp` (`mg_repo_check daw-sandbox-receipt SANDBOX_ROOT|RUN_DIR`): newest run folder; findings `receipt incomplete <field>`, `hash mismatch <name>`, `writer output under host role <name>` (a host output must be a JSON report with `reaper_version` and an `input_sha256` equal to one input); `export_not_host` printed beside every writer output; exit 0/1/2

## Phase 5: User Story 3 - NOT RUN when there is no sandbox (P1)

**Independent test**: no root gives exit 77 and a CTest skip.

- [X] T006 [US3] In `daw_sandbox.cpp` print `daw_sandbox_receipt: NOT RUN` and exit 77 when the root is missing or holds no receipt; add the planted self-test cases (complete receipt passes, missing field, writer output under the host role, hash mismatch, no sandbox)

## Phase 6: User Story 4 - Fixtures F01-F12 (P2)

**Independent test**: `daw.rp218_fixtures` writes 12 files and the independent SMF reader confirms each defining property.

- [X] T007 [US4] Write `tests/daw/rp218_fixtures.cpp` (program `daw_rp218_fixtures OUT_DIR`): F01-F12 of the RP-218 protocol table from hand-built SMF bytes, `fixtures.tsv` (id, property, sha256); check each with `tests/oracles/fileformat/smf.cpp` (for example F08 a zero-length note, F11 running status, F12 64 tracks)

## Phase 7: Polish

- [X] T008 Build `mg_repo_check` and `daw_rp218_fixtures` and run `ctest -R "^daw\.(sandbox_receipt|rp218_fixtures)"` once (speed rule): planted and fixtures pass, `daw.sandbox_receipt` skipped
- [ ] T009 Operator step (Music session, owner's REAPER): run `reaper_sandbox.cmake` on the fixtures and check the receipt with `daw-sandbox-receipt`; until then every host row stays NOT RUN

## Phase 8: Receipt parts of the ledger acceptance (2026-12-20)

- [ ] T010 [US1] In `cmake/owner/reaper_sandbox.cmake` and `cmake/owner/owner_common.cmake` write receipt version 2: `config.template[].sha256_after` (`""` when the file is gone), `config.template_added`, `user_profile {checked, changed}`, `instance {run, settings}` (`sandbox` | `other` | `unknown`), `songs [{input, status}]` (`loaded` | `load_timeout` | `no_report`); pass the run name through `cmake/owner/reaper_import.cmake`, and let `tools/daw/reaper_import_check.lua` write `instance` into each report (FR-018 to FR-021)
- [ ] T011 [US2] In `tools/repo_check/checks/daw_sandbox.cpp` check the new fields, origins and paths, and compare every note and control event through `reaperExactGuard` in `tools/repo_check/checks/daw_reports.cpp`; one planted case for each finding, among them a note that ends one tick late (FR-016 to FR-021)
- [ ] T012 [US1] Add `tests/daw/fake_reaper.cpp` and `tests/daw/SandboxRunner.cmake` (`daw.sandbox_runner_planted`): the runner with a stand-in program and a planted user folder (FR-022)
- [ ] T013 Build and run `ctest -R "^daw\."`; put the old behaviour back (no exact comparison, no template hash after the run), see the tests fail, restore, and record it in `quickstart.md`

## Dependencies

T001 and T002 first; T003-T004 need T002; T005-T006 independent of T003; T007 independent; T008 after all; T009 after T008.
Parallel: T005/T006 and T007 touch disjoint files.
MVP: US1-US3 (receipt, roles, NOT RUN); US4 adds the comparison inputs.
