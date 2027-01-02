# Tasks: Run provenance check against the frozen plan and registration (MG-1833)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provenance-check.md
**Feature test regex**: `^evidence\.provenance_check$` (proposed name; ledger wording note needed). Reruns:
`^evidence\.cli_backend_check$|^evidence\.kit_`.
**Planted faults** (each must fail the test): (a) count compared but not order → the swapped fixture passes; (b) the
served model not compared → the served-model fixture passes; (c) a missing timeout argument treated as matching;
(d) a missing wire log treated as pass; (e) the exit code ignored; (f) a secret-like argument printed in the report.
**Split**: none (about 2-3 h). **Song kinds**: not applicable (run records only).
**Ruling needed**: research confirms the wire-log field names `model_requested`, `model_served`, `effort` (research R1).

## Phase 1: Setup

- [X] T001 (2026-12-23: read before the rewrite c84c6fb445; registration follows that pattern) Re-read `tools/evidence/cli_backend_check.cpp:215-240` (Command registration), `tools/evidence/op_verbs.cpp:200-224`
  (how a recorded call becomes `argv`) and `tools/evidence/kit/records/fidelity.cpp:300-330` (wire-log reading,
  `announce` lines skipped); no changes.

## Phase 2: Foundational

- [X] T002 (2026-12-24: provenance_check.cpp.obj compiled, build2 rc 0) Create `tools/evidence/provenance_check.cpp` with the `provenance-check` Command (options `attempts`, `plan`,
  `registration`, `wire-log`, `out`), input reading and `evidence.provenance.input` refusals (exit 7, no report); add it
  to the `mg_evidence_lib` list in `tools/evidence/CMakeLists.txt` with `# MG-1833: provenance-check`.

## Phase 3: User Story 1 - a faithful run passes (P1)

- [X] T003 (2026-12-24: evidence.provenance_check Passed, prov2; plants a, b, g red) [US1] Implement the comparisons in `tools/evidence/provenance_check.cpp`: calls (lines with `"kind": "call"`)
  → argv `[program, "studio", args...]`; count, then position-by-position argv and exit in `expected_exit`; `--timeout`
  value against `timeout_s`; wire-log calls against `model_requested`, `model_pinned` (served) and `effort`; report
  `mg.evidence.provenance/1` (data-model.md) written only to `--out`; exit 0 on pass.
- [X] T004 (2026-12-24: match case Passed, prov2) [P] [US1] Add fixtures `tests/evidence/provenance/fixtures/match/` (attempts.jsonl, plan.json,
  registration.json, wire.jsonl; synthetic, `mock: true`) and `tests/evidence/provenance/provenance.cmake` case 1:
  exit 0, verdict pass, SHA-256 of each input unchanged after the run.

## Phase 4: User Story 2 - drift marks not run (P1)

- [X] T005 (2026-12-24: drift cases Passed after the overlay fix 9532f1d356; plants c, d, e, h red) [US2] Mismatch list and verdict in `tools/evidence/provenance_check.cpp`: every kind of data-model.md;
  `order` when the same command lines appear in other positions; missing wire log → rules in `not_checked` and
  `not_run`; secret-like values replaced by `<secret-like value>`; report written, then exit 5.
- [X] T006 (2026-12-24: drift cases Passed, prov2) [US2] Add 9 drift fixtures (argv, order, extra, missing, exit, model_requested, model_served, effort,
  timeout; the timeout drift in three variants: a different value, no `--timeout`, two different values), one without a wire log, one malformed, and one with a secret-like argument under
  `tests/evidence/provenance/fixtures/`; cases in `provenance.cmake`: each drift exit 5 with exactly its kind named,
  no wire log exit 5 with `not_checked`, malformed exit 7 with no report, secret value absent from the report.
- [X] T007 (2026-12-24: evidence.provenance_check listed and Passed, prov2 and testC) [US2] Register in `tests/evidence/CMakeLists.txt` (one include) `add_test(NAME evidence.provenance_check
  COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:mg_evidence> -DSRC=... -DWORK=${CMAKE_BINARY_DIR}/evidence/provenance_check
  -P .../provenance.cmake)` with LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "provenance_check: OK".

## Phase 5: Polish

- [X] T008 (2026-12-24: build rc 0; plants a-h each red 1 of 1, reverted, slot clean, rebuilt) Re-configure, build `mg_evidence`, run the feature regex and the reruns; apply planted faults (a)-(f) one at
  a time in a scratch copy and confirm each fails; add the command to the evidence command list (`--help` output) and
  run `^governance\.interface_index$`.

## Dependencies

T001 → T002 → T003 → T005; T004 after T003; T006 after T005; T007 after T004; T008 last.

## Implementation strategy

US1 first (pass path and read-only proof), then all drift kinds.

## Phase 6: Convergence

- [x] T009 Bring evidence.provenance_check into the gate (drop `full` or add a gate-scoped backlog case) per FR-001..FR-006 and SC-001..SC-003 (partial)

## Gate 4c review (2026-12-25)

- T009 open: evidence.provenance_check is not in gate 4c test-product.log (still outside the gate tier).

As built (2026-12-31, branch fix/night-small-1), for the reader of T009: evidence.provenance_check is on the list
MG_GATE_JOINED_TESTS of tests/gate_scope.cmake, so the gate runs it. Not run there yet. The ledger holds the record for another
reason (research, 2026-12-25): one failed call hides the whole report. Phase 7 mends that.

## Phase 7: The hold of 2026-12-25 (branch fix/mg-1833-partial-report)

- [x] T010 (decision 494: no saved red-first run) Test first: a failed call beside another drift, all calls failed, and a legacy log with failed calls, in tests/evidence/provenance/provenance.cmake (FR-007, SC-004)
- [x] T011 Name a failed call as mismatch `call_failed` and compare the other calls, in tools/evidence/provenance_check.cpp (FR-007)
