# Implementation Plan: The last proof send can't be taken twice, and a cut-off line doesn't stop all proof sends

**Branch**: `feat/mg-4774-4777-shared-logs` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4775-mg-4775-proof-budget-one-step/spec.md`

## Summary

Booking a proof send reads the record again, checks the limits and appends, all inside MG-4774's shared step. The reader tells a cut-off booking from other damage and counts it in every share. One function counts used sends for the guard, the preview, the booking and the proof D report.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `mg_core` (`appendRecordLine`, `readRecordLines` of MG-4774); Qt only in the route and the preview

**Storage**: `proof-budget.jsonl`, `mg.proof_budget_row/1`, unchanged; new `proof-budget-count.jsonl`, `mg.proof_budget_count/1`, beside `cli-route.json`

**Testing**: CTest `core.cli_send_guard`, `core.shared_log`, `cli.proof_d_record`, the Claude Code route test and the send preview test

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: desktop app and command line

**Performance Goals**: none; the record holds at most a few dozen lines

**Constraints**: offline; no limit changes; no repair; tests write only in their own folder

**Scale/Scope**: about 100 lines of core code, 3 callers

## Constitution Check

- I Native toolchains: standard library only. Pass.
- II Local-first, Qt-free core: the reader and the booking stay in the core. No connection. Pass.
- III Uncertain requests never resent; spending limits hold: a refused booking starts nothing; a cut-off booking counts as used. Pass.
- IV MIDI: not touched. Pass.
- V Verification: each requirement has a test; today's code is planted and must go red. Pass.
- VI, VII: no quality claim; messages name the file without its folder. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-002** `src/ai/proof_budget.cpp` `appendProofBudgetRow`: inside the check of `appendRecordLine` it reads the record, asks `proofSpentRefusal` and returns the row. Codes: `proof.budget_spent`, `proof.budget_unreadable`, `proof.budget_write`. `src/qt/cli_studio_route.cpp` turns the first into `cli.proof.budget_spent`, the others into `cli.proof.budget_unknown`, before the program starts and before the call is counted.
- **FR-003, FR-004** `readProofBudget`: a line that isn't a row but is the start of one gives a row with `cutOff`. `proofUse` counts it in the total and in every share.
- **FR-005** the shared step starts a fresh line and never changes earlier bytes.
- **FR-006** any other line: `proof.budget_unreadable` with file name, line number and what to do. `SendFacts::proofRecordProblem` carries the text into the refusal.
- **FR-007** `CliSendPreview::proofRecordProblem`; `callsLeft.proof` is empty; `src/gui/cli_send_preview.cpp` says "not known" and why.
- **FR-008** `countedRows` and `noteRows` in `src/ai/proof_budget.cpp`: the count is read before the record and written after the booking, so it is never higher than the record. `readProofBudget` refuses a record with fewer rows; `initProofBudget` refuses a missing record when the count file is there or the settings log has an earlier "proof run" entry. `CliStudioRoute::setSettings` gives `cli.proof.budget_unknown` and leaves the settings as they were.
- **FR-008, FR-009** no function removes or changes a row; `proofBudgetRowLine` is unchanged.
- **FR-010** `src/cli/studio/studio_proof_d.cpp`: counts from `proofUse`; `budget_cut_off_lines` only when there are any; `over_cap` looks at whole D bookings and at the total.
- **FR-011** `proofUse` and `proofSpentRefusal` in `src/ai/cli_send_guard.cpp` serve the guard, the preview, the booking and the report.

## Project Structure

```text
include/midigenesis/ai/cli_send_guard.h   src/ai/cli_send_guard.cpp      # cutOff, proofUse, proofSpentRefusal
include/midigenesis/ai/proof_budget.h     src/ai/proof_budget.cpp        # reader and booking
include/midigenesis/qt/cli_studio_route.h src/qt/cli_studio_route.cpp    # codes, reason for the preview
src/gui/cli_send_preview.cpp              src/cli/studio/studio_proof_d.cpp
tests/core_standalone/cli_send_guard_check.cpp  tests/core_standalone/shared_log_check.cpp
tests/qt/test_claude_cli_studio_route.cpp       tests/gui/test_cli_send_preview.cpp  tests/cli/proof_d_record.cmake
```

**Structure Decision**: existing files only.

## Plants

| Plant | Change back to today's code | Must turn red |
|---|---|---|
| P1 | the booking appends without reading and checking again | `core.shared_log` (`proof_race`), `core.cli_send_guard` and `test_claude_cli_studio_route` (`lastProofSendTakenDuringThisSend`) |
| P2 | a cut-off line refuses like other damage | `core.cli_send_guard` |
| P3 | a cut-off line is skipped (free) | `core.cli_send_guard` |
| P4 | a missing record is made anew (today's code) | `core.cli_send_guard` and the route test |
| P5 | a record with fewer rows than counted is taken | `core.cli_send_guard` and the route test |
| P6 | the cap change is logged before the proof run is checked | `test_claude_cli_studio_route` (refused choice) |

## Complexity Tracking

No violations.
