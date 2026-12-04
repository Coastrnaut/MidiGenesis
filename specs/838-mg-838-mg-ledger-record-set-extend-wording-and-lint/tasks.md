# Tasks: mg_ledger record, set, extend, wording and lint (MG-838, R6-262)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/mg_ledger-cli.md, quickstart.md
**Tests**: required (test-first): `governance.r6_ledger_cpp_record_diff`, `governance.r6_ledger_cpp_set_diff`,
`governance.r6_ledger_cpp_lint_diff`. Each case of data-model.md is a test case that fails (DIFFERENT or unknown
command) before the command it guards exists. Existing suites named as prefixes stay green.

## Phase 1: Setup

- [ ] T001 Record the pre-change test name list (`ctest --preset windows-msvc-release -N`) to `.autonomy/evidence/MG-838/ctest-names-before.txt`

## Phase 2: Foundational (harness and shared library pieces)

- [ ] T002 Extend the harness in tests/ledger_cpp/ledger_diff.cmake: per-case `CASE_ARGS` with `@SIDE@`, `COMPARE_FILES`, per-case and global `WRITES`, `FIXED_NOW` (env `MG_LEDGER_NOW`, ledger.py run through the wrapper), stdout normalisation of the side folders to `@SIDE@`
- [ ] T003 [P] Add the fixed-clock wrapper tests/ledger_cpp/fixed_now.py (imports scripts/ledger.py by path, replaces `now()`, calls `main()`; run with `python -I`)
- [ ] T004 Add `WRITES` and `FIXED_NOW` options to `mg_ledger_diff_command` in cmake/MidiGenesisLedger.cmake
- [ ] T005 Register the three named tests (literal `add_test` names, TIMEOUT 900, labels `governance;ledger_cpp`, `NATIVE_EOL`, `WRITES`, `FIXED_NOW`) over cases/record, cases/set, cases/lint in tests/ledger_cpp/CMakeLists.txt
- [ ] T006 [P] Add tools/ledger/clock.h/.cpp (`nowIso()`, `MG_LEDGER_NOW`), tools/ledger/output.h/.cpp (`printArgs`, moved from main.cpp), tools/ledger/canon.h/.cpp (`dumpCompact(v, sortKeys, ensureAscii)`)
- [ ] T007 Add `saveLedger` (top-level `updated_utc`, `.json.tmp` then rename) and the full plan fields (name, phase, slug, scope, acceptance) of `parseSpec` in tools/ledger/ledger.h/.cpp; expose `idSetChange` and `docBlob` in tools/ledger/validate.h/.cpp; list the new files in tools/ledger/CMakeLists.txt

**Checkpoint**: harness runs; the three tests are registered and fail (no command yet).

## Phase 3: User Story 1 - record and extend (P1)

**Independent test**: `governance.r6_ledger_cpp_record_diff`

- [ ] T008 [US1] Write the record cases 01-09 of data-model.md in tests/ledger_cpp/cases/record/ (recorded manifest = MG-836 `evidence[0]`; pending feature planted on MG-869; BOM copy and outside-root copy written by the case)
- [ ] T009 [US1] Write the extend cases 10-20 of data-model.md in tests/ledger_cpp/cases/record/ (cut copy to 643 records without `round6`/`round6_amendments`; bad manifest copy; write-manifest with `COMPARE_FILES`)
- [ ] T010 [US1] Run the test and confirm it fails before the commands exist (evidence: log of the failing run)
- [ ] T011 [US1] Implement `cmdRecord` (cmd_record + fill_started/bound_start) in tools/ledger/commands.cpp and its argument parsing in tools/ledger/main.cpp
- [ ] T012 [US1] Implement `cmdExtend` (ROUND4/5/6 configuration, round_records, id_map_notes, proposal_notes, build_record, build_manifest, plan_extend, uncommitted_change, check/write manifest) in tools/ledger/commands.cpp and main.cpp
- [ ] T013 [US1] Build Release and run `governance.r6_ledger_cpp_record_diff` until every case is SAME

## Phase 4: User Story 2 - set and wording (P1)

**Independent test**: `governance.r6_ledger_cpp_set_diff`

- [ ] T014 [US2] Write the set cases 01-09 of data-model.md in tests/ledger_cpp/cases/set/ (unticked-checklist case copies MG-836's spec folder into CASE_DIR with one `- [ ]` and points `spec_path` at it)
- [ ] T015 [US2] Write the wording cases 10-15 of data-model.md in tests/ledger_cpp/cases/set/ (reuse the MG-327 setups of cases/validate/_stale.cmake and 39-stale-id-set-changed.cmake)
- [ ] T016 [US2] Run the test and confirm it fails before the commands exist
- [ ] T017 [US2] Implement `cmdSet` (no-reopen rule, owner override note, options, fill_started, validator refusal filtered by `ID:`) in tools/ledger/commands.cpp and main.cpp
- [ ] T018 [US2] Implement `cmdWording` in tools/ledger/commands.cpp and main.cpp
- [ ] T019 [US2] Build Release and run `governance.r6_ledger_cpp_set_diff` until every case is SAME

## Phase 5: User Story 3 - lint (P1)

**Independent test**: `governance.r6_ledger_cpp_lint_diff`

- [ ] T020 [US3] Write the lint cases 01-08 of data-model.md in tests/ledger_cpp/cases/lint/ (before file written to CASE_DIR; planted reopen, attempts, no-start on MG-836/MG-835/MG-869; frozen drift on Round 6 pass features)
- [ ] T021 [US3] Run the test and confirm it fails before the command exists
- [ ] T022 [US3] Implement `cmdLint` (lint_transitions, frozen_findings of premerge_check.py) in tools/ledger/commands.cpp and main.cpp
- [ ] T023 [US3] Build Release and run `governance.r6_ledger_cpp_lint_diff` until every case is SAME

## Phase 6: Polish and evidence

- [ ] T024 Extend the portability scan of tests/ledger_cpp/negative.cmake to the new files (no `windows.h`, `cmd /c`, `powershell`) and keep `governance.r6_ledger_cpp_negative` green
- [ ] T025 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_ledger_cpp_record_diff|governance\.r6_ledger_cpp_set_diff|governance\.r6_ledger_cpp_lint_diff)"` gives Total Tests: 3; record the `ctest -N` diff (only the three new names added) in `.autonomy/evidence/MG-838/parity.md`
- [ ] T026 Run the named tests (`R6RX` form of P5) and `^governance\.r6_ledger_cpp_` in windows-msvc-release; core-release build and tests skipped (B6, gate covers)
- [ ] T027 Write `.autonomy/evidence/MG-838/ledger-diff.md` (the three reports), `parity.md` (command, test, result) and the run records (command, exit code, log sha256, revision); confirm the live ledger SHA-256 is unchanged
- [ ] T028 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), merge main, full Release ctest, final report (P9)

## Dependencies

Phase 1 → Phase 2 → US1, US2, US3 (independent of each other after Phase 2; all share commands.cpp, so done in
sequence) → Phase 6. Within each story: cases → failing run → implementation → passing run.

## Parallel opportunities

T003 and T006 touch disjoint files. Story phases edit the same commands.cpp/main.cpp and run sequentially.

## Implementation strategy

MVP = Phase 2 + US1 (record is the gate's write). Then US2, US3, then evidence.
