# Tasks: Kit attempt lineage, integrity, fidelity checker and replay (MG-1044)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Start condition**: pipelined. Implement only after MG-1043 is implemented on this branch. Two slices
(Clarifications): slice a = Phases 1-8 (US1-US6), slice b = Phases 9-10 (US7-US8). Tests are requested by the spec;
every expected verdict is hand-written from the research tables before the checker exists.

## Phase 1: Setup

- [X] T001 Add `tools/evidence/kit/records/{record.h,record.cpp,lineage.cpp,integrity.cpp,sanitize.cpp,replay.cpp,fidelity.cpp}` to `tools/evidence/CMakeLists.txt` after the MG-1043 sources; register the seven commands in the kit command table
- [X] T002 [P] Register `evidence.r8_kit_rec_{lineage,verify,sanitize,recover,curate,replay,fidelity_s8,fidelity_s9,seed_request,refusal}` in `tests/evidence/CMakeLists.txt` running `tests/evidence/kit/records.cmake -DMODE=<name>`, label `evidence`, TIMEOUT 600, pass on exit status only (no PASS_REGULAR_EXPRESSION; governance.r6_test_honesty)

## Phase 2: Foundational

- [X] T003 Implement the attempt-record reader in `tools/evidence/kit/records/record.cpp`: last line per attempt is terminal; truncated or invalid lines reported by line number and the attempt treated `incomplete`; closed status set "`ok, refused, provider_error, uncertain, invalid_export, not_sent, not_run, failed, timeout, child_failed, cancelled, incomplete`" (other values `evidence.kit.status_unknown`); `refusal_code` always present, "" unless `refused`
- [X] T004 Implement the redaction helper in `tools/evidence/kit/records/record.cpp` (research R4: `secretLike` words, user home paths, host name → `<redacted>`, cut to 300 characters)

## Phase 3: US1 lineage (P1, slice a)

- [X] T005 [P] [US1] Planted folder `tests/evidence/kit/records/lineage/` (success, failure, retry of the failure, skipped) and a cross-unit retry copy; `expected.json` (4 ids, 3 units)
- [X] T006 [US1] Implement `kit lineage` (`mg.kit.lineage/1`; `evidence.kit.lineage` on duplicate id or cross-unit retry) in `tools/evidence/kit/records/lineage.cpp`
- [X] T007 [US1] Lineage test mode in `tests/evidence/kit/records.cmake`, including the refused-then-repaired unit (first-attempt code reported)

## Phase 4: US2 integrity (P1, slice a)

- [X] T008 [P] [US2] Planted folders `records/verify/{clean,tampered,missing,unlisted,escape}` (MIDI from a dev fixture; `escape` has an `index.csv` row `../x`)
- [X] T009 [US2] Implement `kit verify` for `--run-dir` and `--index/--root` in `tools/evidence/kit/records/integrity.cpp`: recompute sha256 and size, canonical MIDI parse with the core reader, findings `sha256_mismatch, size_mismatch, parse_failed, missing, unlisted`, path escape refused before opening (`evidence.kit.path_escape`)
- [X] T010 [US2] Verify test mode (clean passes; each planted case named by path; escape refused)

## Phase 5: US3 sanitize (P1, slice a)

- [X] T011 [P] [US3] Planted folder `records/sanitize/planted` with the fake key `sk-ant-api03-TESTONLY` plus 40 characters, a `C:\Users\someone\` path and a host name in `reason` and an extra field
- [X] T012 [US3] Implement `kit sanitize` in `tools/evidence/kit/records/sanitize.cpp`: allow-list from the spec Clarifications, non-loopback `endpoint_host` → `remote`, `view.json` with `raw_listing_sha256` and `dropped_fields`, refuse VIEW inside or equal to DIR (`evidence.kit.view_inside_raw`), raw folder byte-unchanged
- [X] T013 [US3] Sanitize test mode (0 planted values in the view; hashes kept; dropped list; raw listing unchanged; refusal)

## Phase 6: US4 recovery (P1, slice a)

- [X] T014 [US4] Implement `kit recover` in `tools/evidence/kit/records/integrity.cpp`: `stopped_at` = `artifact|index|terminal` from `.part`, renamed artifact, index row and terminal line; append `incomplete`; refuse writes onto an accepted artifact (`evidence.kit.no_overwrite`)
- [X] T015 [US4] Recover test mode: journal pause hooks at the three write points of an MG-1043 mock run, kill with the process helper, recover; 0 accepted artifacts changed

## Phase 7: US5 curate (P2, slice a)

- [X] T016 [US5] Implement `kit curate` (`mg.kit.curated/1`; `selection: curated`, `evidence_use: not_unbiased`; pick `reason` and `rights` "1-300 characters", `chooser` required; refuse not-ok or unverified picks `evidence.kit.curate_refused`) in `tools/evidence/kit/records/sanitize.cpp`
- [X] T017 [US5] Curate test mode (2 of 6 picked; run folder byte-unchanged; not-ok pick refused; empty rights refused)

## Phase 8: US6 replay (P2, slice a)

- [X] T018 [US6] Make the MG-1043 transport seam record each response as `responses/<attempt_id>-<seq>.json` with its sha256 in the terminal line (`tools/evidence/kit/ops/registry.cpp`)
- [X] T019 [US6] Implement `kit replay` in `tools/evidence/kit/records/replay.cpp`: version check first (`unavailable: operation <id>/<version>`, nothing run), native rerun with recorded seeds, recorded responses through the spy, per-attempt `equal|differs|unavailable`
- [X] T020 [US6] Replay test mode (planted mock run all `equal`, real sends 0; missing response `unavailable`; unknown operation version `unavailable` with nothing run)

## Phase 9: US7 fidelity checker (P1, slice b)

- [X] T021 [P] [US7] Dev rules file `resources/kit/fidelity-rules-dev.json` (`mg.kit.fidelity_rules/1`: constants as planted hashes, arm map of both designs, M1-M8 required fields and checks, S9-6 global checks, `flag_rate` 0.05) plus a row in the resources MANIFEST
- [X] T022 [P] [US7] Planted families with hand-written `expected.json`: `records/s8/` (the ten rev10 section 9 rows, the rate rows as 20-unit blocks), `records/s9_mech/` (8 pass + 8 fail + the 2 extra rows), `records/s9_codes/` (one record per S9-13 code), with `manifest.json`, `pins.json`, `plan.json`, `wire.jsonl`
- [X] T023 [US7] Implement `kit fidelity` in `tools/evidence/kit/records/fidelity.cpp`: rules-file sha256 and validity check, per-mechanism required fields (`field_missing`), clause checks S9-6 to S9-12b, route scope of S9-6 (FR-011a), `not_checked` without wire log, pre-dispatch line later than the attempt's first wire-log line → `field_missing` for the late fields, per-arm table over scored units, rate and flag above 5%, `attempts_total` = ledger count
- [X] T024 [US7] Implement `seed_mismatch` via `mg.kit.order/1` and `request_differs` (S-nolock vs paired S `first_request_sha256`; W vs paired S `scope_stripped_request_sha256`) in `tools/evidence/kit/records/fidelity.cpp`
- [X] T025 [US7] Test modes `fidelity_s8`, `fidelity_s9` and `seed_request` (FB-011 swapped pair, two one-byte request cases, a zero-attempt block giving an empty verdict list and no flag, a
  late pre-dispatch line)

## Phase 10: US8 refusal code and status set (P1, slice b)

- [X] T026 [P] [US8] Planted records `records/refusal/01..08` per study400 section 1.3 tests 1-8, `expected.json`
- [X] T027 [US8] Implement `refusal_code_missing` (refused S, S-nolock or D with empty or non-workspace code; `mcp.compile.locked` is not a workspace code) and `refusal_code_unexpected` in `tools/evidence/kit/records/fidelity.cpp`
- [X] T028 [US8] Refusal test mode (tests 1-8) and test 9: run the existing comparative-benchmark tests by name through the test token and record that they pass unchanged

## Phase 11: Polish

- [X] T029 Run the targeted tests through the test token: `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results here
  Results 2026-12-10 (slot-1, test token, Release Ninja, head after da5adfc94): r8_kit_ plus evolution.scoped_request 39/39 passed; docs 49/49 passed; governance 350 run: the 16 wrong_build stale-binary failures (r6_runner_*, r6_pipeline_reuse, r6_selfcheck_*, r6_reproduce_*, r6_release_*, r6_evidence_build_configurations) pass on a fresh full build (rerun 16/17), r6_model_ref_single_source fixed and passing, quality_gate and quality_gate_negative pass after the T11 fake-key fix (da5adfc94); remaining failures are the known integ ones not to fix: EBR-007 (r6_evidence_build_record), r8_dispositions, r8_spec_readers, r8_loc_census.
- [X] T030 Report the slice layout and the evidence of each slice to the PM in the feature notes (plan.md divergence section)

## Dependencies

Phase 1-2 before all stories. US1-US3 independent of each other; US4 and US6 need the MG-1043 run folder; US5 needs
US2 (verify). US7 needs T003 and the MG-1043 order generator; US8 needs US7's checker. Slice b can start once T003 is
done.

## Parallel examples

T005, T008, T011 together; T021, T022, T026 (fixtures) together.

## Implementation strategy

Slice b first if the 400 USD study timeline needs the checker earlier (it blocks the paid pilot, S9-13); otherwise
slice a MVP = US1, US2, US4.
