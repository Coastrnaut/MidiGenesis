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

- [ ] T001 Re-read `tools/evidence/cli_backend_check.cpp:215-240` (Command registration), `tools/evidence/op_verbs.cpp:200-224`
  (how a recorded call becomes `argv`) and `tools/evidence/kit/records/fidelity.cpp:300-330` (wire-log reading,
  `announce` lines skipped); no changes.

## Phase 2: Foundational

- [ ] T002 Create `tools/evidence/provenance_check.cpp` with the `provenance-check` Command (options `attempts`, `plan`,
  `registration`, `wire-log`, `out`), input reading and `evidence.provenance.input` refusals (exit 7, no report); add it
  to the `mg_evidence_lib` list in `tools/evidence/CMakeLists.txt` with `# MG-1833: provenance-check`.

## Phase 3: User Story 1 - a faithful run passes (P1)

- [ ] T003 [US1] Implement the comparisons in `tools/evidence/provenance_check.cpp`: calls (lines with `"kind": "call"`)
  → argv `[program, "studio", args...]`; count, then position-by-position argv and exit in `expected_exit`; `--timeout`
  value against `timeout_s`; wire-log calls against `model_requested`, `model_pinned` (served) and `effort`; report
  `mg.evidence.provenance/1` (data-model.md) written only to `--out`; exit 0 on pass.
- [ ] T004 [P] [US1] Add fixtures `tests/evidence/provenance/fixtures/match/` (attempts.jsonl, plan.json,
  registration.json, wire.jsonl; synthetic, `mock: true`) and `tests/evidence/provenance/provenance.cmake` case 1:
  exit 0, verdict pass, SHA-256 of each input unchanged after the run.

## Phase 4: User Story 2 - drift marks not run (P1)

- [ ] T005 [US2] Mismatch list and verdict in `tools/evidence/provenance_check.cpp`: every kind of data-model.md;
  `order` when the same command lines appear in other positions; missing wire log → rules in `not_checked` and
  `not_run`; secret-like values replaced by `<secret-like value>`; report written, then exit 5.
- [ ] T006 [US2] Add 9 drift fixtures (argv, order, extra, missing, exit, model_requested, model_served, effort,
  timeout; the timeout drift in three variants: a different value, no `--timeout`, two different values), one without a wire log, one malformed, and one with a secret-like argument under
  `tests/evidence/provenance/fixtures/`; cases in `provenance.cmake`: each drift exit 5 with exactly its kind named,
  no wire log exit 5 with `not_checked`, malformed exit 7 with no report, secret value absent from the report.
- [ ] T007 [US2] Register in `tests/evidence/CMakeLists.txt` (one include) `add_test(NAME evidence.provenance_check
  COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:mg_evidence> -DSRC=... -DWORK=${CMAKE_BINARY_DIR}/evidence/provenance_check
  -P .../provenance.cmake)` with LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "provenance_check: OK".

## Phase 5: Polish

- [ ] T008 Re-configure, build `mg_evidence`, run the feature regex and the reruns; apply planted faults (a)-(f) one at
  a time in a scratch copy and confirm each fails; add the command to the evidence command list (`--help` output) and
  run `^governance\.interface_index$`.

## Dependencies

T001 → T002 → T003 → T005; T004 after T003; T006 after T005; T007 after T004; T008 last.

## Implementation strategy

US1 first (pass path and read-only proof), then all drift kinds.
