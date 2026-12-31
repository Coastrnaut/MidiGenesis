# Implementation Plan: A self-check with other programs keeps a registered run's self-check record

**Branch**: `feat/mg-5369-dev-selfcheck-keeps-record` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

Before the command `mg_evidence selfcheck` checks anything, it reads the folder's record once and decides whether its own result
may be saved. If not, it writes neither file, prints the result as always and a note on the error output.

## Technical Context

**Language/Version**: C++20, `mg_evidence`, Qt-free
**Primary Dependencies**: none new
**Storage**: `selfcheck.json` and `selfcheck-probe.json` of a run folder
**Testing**: CTest `evidence.selfcheck_keeps_record`, made-up folders only
**Target Platform**: Windows, Linux, macOS
**Performance Goals**: the test under 10 s, so that it can be in the gate
**Constraints**: the printed result and the exit codes stay as they are; `run-all` isn't touched
**Scale/Scope**: about 35 lines in two files, one test program

## Constitution Check

| Rule | Holds |
|---|---|
| Qt-free core | yes, mg_core isn't touched |
| Offline default | yes, nothing is sent |
| Evidence kept | yes, that is the purpose |
| Records of finished features not reopened | yes: MG-790 and MG-908 stay as they are; the contract here says what changes |
| Frozen experiment files | not touched |

## Project Structure

```text
tools/evidence/selfcheck.h, selfcheck.cpp      the decision, and no writing when the record is kept
tools/evidence/registry_commands.cpp           the note on the error output
tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp   the test
tests/r6/experiments.cmake, tests/gate_scope.cmake   its registration
```

## Complexity Tracking

None.
