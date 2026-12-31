# Implementation Plan: Retired negative harnesses keep their failure reasons (MG-2738)

**Branch**: `feat/mg-1083-2739-python-retire` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

In `mg_repo_check batch-parity` (tools/repo_check/checks/batch_parity.cpp), records whose `mg` is in
`negativeCoverage()` (MG-866) get two rules: a check that replaces files must record at least one negative case
(unless named in `noNegativeHarness()` with evidence: studio-cli), and every negative case must record a failure
reason (exit 2, or defects >= 1 and digest not `e3b0c44298fc1c14`). Six planted self-test records. Both `checks` and `selftest_only` entries are read. `trace.md` maps
AC-1/AC-2.

## Technical Context

**Language/Version**: C++20, Qt-free mg_repo_check | **Testing**: `backlog.mg_2738.sc001_real_records_covered`
(real records, `batch-parity --negatives`) and `backlog.mg_2738.ac01_negative_needs_a_reason` (the batch-parity self-test); the first plan's
`governance.r6_repo_check_batch_parity` was retired at cf1b87619f | **Platform**: Windows,
Linux, macOS | **Constraints**: no parity record change; existing registrations, CTest names and pass patterns stay, two are added (FR-005)

## Constitution Check

Qt-free C++ tooling; offline; no Python. Pass.

## Project Structure

```text
tools/repo_check/checks/batch_parity.cpp   rules + planted records, --negatives (the rules on the committed records)
tests/repo_check/batches/mg-2738.cmake     the two registrations
specs/2738-.../trace.md                    AC-1..AC-3 trace
```
