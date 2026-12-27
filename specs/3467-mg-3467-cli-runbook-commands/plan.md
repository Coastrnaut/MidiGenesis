# Implementation Plan: CLI backend runbook commands (MG-3467)

**Branch**: `feat/mg-3437-3462-cli-messages` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Add `mg_real_run --help` (from optionNamesFor, the table that refuses unknown options), give the runbook the preflight
and `--backend cli` lines, and teach tests/evidence/cli_backend/runbook.cmake to check mg_real_run lines against the help
(REAL_RUN given only when the target exists), with three fixtures in the self-test.

## Technical Context

**Language/Version**: C++20 (mg_real_validation, Qt Core), CMake script
**Testing**: `docs.cli_runbook`, `docs.cli_runbook_selftest`; `test_real_validation_authz` (option refusal unchanged)
**Constraints**: `--help` reads and sends nothing; the test command stays cmake (tier check MG-1081)

## Constitution Check

- Tooling is C++ and CMake, no new Python. PASS
- Offline default: help only. PASS

## Project Structure

```text
tests/tools/real_validation.cpp                         # --help in run()
docs/lab/engineering/runs/cli-backend-runbook.md        # two command lines
tests/evidence/cli_backend/runbook.cmake                # mg_real_run rule + self-test cases
tests/evidence/cli_backend/cli_backend.cmake            # REAL_RUN when the target exists
tests/evidence/cli_backend/fixtures/runbook/            # real-run-ok, bad-real-run-option, bad-real-run-command
```
