# Implementation Plan: CLI backend runbook (MG-1224)

**Branch**: `feat/mg-1220-1224-cli-lanes` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

A short Markdown runbook at docs/lab/engineering/runs/cli-backend-runbook.md and a cmake -P docs check
(tests/evidence/cli_backend/runbook.cmake) that compares the runbook's `mg_evidence` and `mg_repo_check` lines with the
built tools' help. Registered in tests/evidence/cli_backend/cli_backend.cmake as `docs.r8_cli_runbook` and
`docs.r8_cli_runbook_selftest` (planted runbooks in fixtures/runbook/).

## Technical Context

**Language/Version**: CMake 3.25 script mode, Markdown | **Dependencies**: built mg_evidence and mg_repo_check (help and
list only) | **Testing**: CTest, label docs | **Target Platform**: Windows, Linux, macOS | **Constraints**: no lane, provider
or real `claude` run; no Python (CLAUDE.md tooling rule) | **Scale**: runbook about 120 lines, check about 120 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: CMake script check, no Python |
| II Offline | Pass: help output only |
| Docs readability (CLAUDE.md 2026-12-10) | Pass: plain English, no regex needed to read or run |

Post-design: pass.

## Dependency and divergence

MG-1209 and MG-1215 are not on this branch: the runbook describes them in prose (FR-005). When they land, their command
lines join the code blocks and the check covers `mg_real_run` through its help (follow-up note in tasks.md).

## Project Structure

```text
docs/lab/engineering/runs/cli-backend-runbook.md
tests/evidence/cli_backend/runbook.cmake
tests/evidence/cli_backend/fixtures/runbook/{ok.md,bad-command.md,bad-option.md,bad-check.md,claude-line.md,empty.md}
tests/evidence/cli_backend/cli_backend.cmake   (two add_test calls)
```

## Complexity Tracking

None.
