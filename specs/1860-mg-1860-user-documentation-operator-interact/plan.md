# Implementation Plan: Studio action audit rows relabelled to existing studio commands (MG-1860)

**Branch**: `feat/g-docs-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Relabel the planned rows of the studio action audit that already have a studio command (27 rows) and point the 8 rows
without one at MG-3783. Add a `planned_passed` defect to `mg_repo_check studio-action-audit`: a planned value that names
an MG feature recorded pass in the ledger fails the audit. Keep the existing `unknown_command` defect for a studio row
without a command. Regenerate the audit, and add the acceptance test
`backlog.cap_0342.ac01_cover_remaining_studio_action_headle`, which runs the real audit and a planted scratch copy.

## Technical Context

**Language/Version**: C++20 (mg_repo_check); CMake 3.25 script for the test driver
**Primary Dependencies**: mg_repo_check (Qt-free, reads files only); midigenesis and midigenesis_ws `--help` listings
**Storage**: the hand-edited map `tests/cli/studio/audit/coverage-map.json`; generated audit JSON and Markdown
**Testing**: CTest `governance.r6_studio_action_audit`, `docs.r6_studio_action_audit`, the repo_check self-test, and the
new `backlog.cap_0342.ac01_cover_remaining_studio_action_headle`
**Target Platform**: Windows x64 of record; portable CMake and C++ (Linux and macOS unchanged)
**Project Type**: repository check and test data
**Performance Goals**: the audit stays a few seconds (three `--help` runs, file reads)
**Constraints**: offline; no product behaviour change; no new studio commands (MG-3783)
**Scale/Scope**: one map, one check, one test driver, two generated files

## Constitution Check

- I. Native toolchains: C++ and CMake only. PASS
- II. Offline, deterministic: reads files and `--help` output; no network. PASS
- III. Modular: the check stays in tools/repo_check; mg_core untouched. PASS
- IV. MIDI correctness: not affected. PASS
- V. Proportionate verification: one acceptance test with planted negatives plus self-test cases. PASS
- VI. No unsupported claims: the audit now refuses a planned claim for finished work. PASS
- VII. Provenance: the ledger is read only. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/1860-mg-1860-user-documentation-operator-interact/    spec, plan, research, data-model, quickstart, contracts/, tasks
tests/cli/studio/audit/coverage-map.json                    # 27 rows to studio, 8 to planned:MG-3783, 4 planned_commands removed
tools/repo_check/checks/studio_action_audit.cpp             # ledger pass set, planned_passed defect, self-test cases
tests/resources/generated/reference/cli/studio-action-audit.json, .md   # regenerated (MODE=write)
tests/cli/studio/audit/cap_0342_ac01.cmake                  # new acceptance driver
tests/cli/CMakeLists.txt                                    # registers the acceptance test beside the audit tests
tests/r6/end_user_paths/honesty-reasons.json                # reviewed entry for the new driver
tests/governance/gate_core_step/core-step-dropped-tests.tsv # row if the core filter drops the test
```

## Design

1. Ledger read: besides the id set, collect the ids whose `state` is `pass` (`Inputs::passedIds`).
2. `resolve` for kind `planned`: after the form check, if the value is in `passedIds`, defect
   `planned_passed <where>: '<id>' has passed; mark the row studio with its command or name the open feature`.
3. A loop over every `planned_commands` entry applies the same rule (used or not).
4. Self-test: a planted ledger with a passed id; a row and a planned_commands entry naming it are reported; a pending id
   is accepted.
5. The driver copies the five inputs into `WORK/root`, captures the three `--help` outputs as the audit driver does, runs
   the check on the real root (expects exit 0 and `0 defects`), then plants in the copy (one planned row relabelled to a
   studio command that does not exist, one planned row naming MG-691) and expects exit 1 with both defect lines; it prints
   `cap_0342 ac01: OK` only when every expectation holds.
