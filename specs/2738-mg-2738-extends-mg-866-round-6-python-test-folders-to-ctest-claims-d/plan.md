# Implementation Plan: Retired negative harnesses keep their failure reasons (MG-2738)

**Branch**: `feat/mg-1083-2739-python-retire` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

In `mg_repo_check batch-parity` (tools/repo_check/checks/batch_parity.cpp), records whose `mg` is in
`negativeCoverage()` (MG-866) get two rules: a check that replaces files must record at least one negative case
(unless named in `noNegativeHarness()` with evidence: studio-cli), and every negative case must record a failure
reason (exit 2, or defects >= 1 and digest not `e3b0c44298fc1c14`). Six planted self-test records. Both `checks` and `selftest_only` entries are read. `trace.md` maps
AC-1/AC-2.

## Technical Context

**Language/Version**: C++20, Qt-free mg_repo_check | **Testing**: existing `governance.r6_repo_check_batch_parity`
(real records) and the batch-parity self-test run by `governance.r6_repo_check_helpers` | **Platform**: Windows,
Linux, macOS | **Constraints**: no parity record, registration, CTest name or pass pattern change

## Constitution Check

Qt-free C++ tooling; offline; no Python. Pass.

## Project Structure

```text
tools/repo_check/checks/batch_parity.cpp   rules + planted records
specs/2738-.../trace.md                    AC-1..AC-3 trace
```
