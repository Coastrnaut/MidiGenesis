# Implementation Plan: A refused evidence entry also ends with a failing exit code (MG-2085)

**Branch**: `feat/done-main-2-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. This plan names the lines and tests that prove the exit code beside the printed refusal.

## Technical Context

Qt-free C++ tool `mg_evidence`, offline. No new file, option, stored data or contract, so there is no research.md,
data-model.md or contracts folder. Risk area: money, in doubt (decision 494), so one planted
fault is a task of its own (T005). The guard that keeps paid and sealed entries from running
belongs to MG-2084 and MG-3810; its tests are only read here.

## Constitution Check

V (honest verification): only tests that ran are named, with what they do not cover. All other principles: untouched. Pass.

## What proves each requirement

Code: `runCli` in `tools/evidence/cli.cpp` catches every `EvidenceError`, prints its message (with `--json` also its code)
and returns its exit code; `main` in `tools/evidence/main.cpp` ends the process with that value. `kExitRefused` is 7
(`tools/evidence/cli.h`). The refusals of sealed and paid entries are raised in `tools/evidence/status_guard.cpp`.

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-002 | `evidence.sealed_equiv_run_refused` | `tests/evidence/equiv/refuses.cmake`, mode sealed: six ways to name a sealed entry and a missing list; the real program, exit code 7, printed code, and the id for the six |
| FR-001, FR-002 | `evidence.sealed_prereg_entry_refused`, `evidence.sealed_prereg_script_refused` | `tests/evidence/sealed_prereg/sealed_prereg.cmake`, function `refused`: the same through `run --entry` |
| FR-001, FR-002 | `evidence.status_guard_sealed`, `_paid`, `_single`, `_list` | `tests/evidence/status_guard/test_status_guard.cpp`: `run` and `run-all` refuse sealed and paid entries with 7; here the value that `main` returns is read inside the test |
| FR-001, FR-002 | `evidence.run_all_named_sealed_refused` | `tests/evidence/run_all_skips/run_all_skips.cpp`, mode named: the real program, `run-all --only` with a sealed and with a paid entry, exit code 7 and the printed code |
| FR-003 | the three `evidence.sealed_*` tests | entry E90 in `refuses.cmake`, function `runs` in `sealed_prereg.cmake`: allowed entries run, exit code 0 |
| Edge case, unreadable record | `evidence.status_guard_malformed` | exit code 3 |

Not covered: the tests read the refusal in the `--json` form; the plain form goes through the same function `fail` in
`cli.cpp`. Paid entries are also refused by the real program in `evidence.run_all_named_sealed_refused`.

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): all nine
passed, tests 3775, 5303, 5304, 5305 and 5581 to 5585.

## Project Structure

`specs/2085-mg-2085-evidence-checks-mg-evidence-system-interact/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
No source file changes.
