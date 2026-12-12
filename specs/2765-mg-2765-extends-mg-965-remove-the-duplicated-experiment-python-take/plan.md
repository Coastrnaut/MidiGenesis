# Implementation Plan: Wording note on MG-965 amendment 003 (MG-2765)

**Branch**: `feat/mg-1083-2739-python-retire` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Write the wording note (feature folder + MG-965 ledger notes via `mg_ledger wording`) and one CTest,
`backlog.r8_492.ac01`, a `cmake -P` driver `tests/governance/r8/mg965_wording_note.cmake` that finds the four fixed
phrases in both sources and rejects planted inputs (reverted ledger state, one omission per fact).

## Technical Context

**Language/Version**: CMake 3.28+ script mode (`cmake -P`), `string(JSON)` for the ledger read
**Primary Dependencies**: none (no Python, no build target)
**Storage**: `.autonomy/ledger.json` (read only in the test), note file in the feature folder
**Testing**: CTest, label `governance`; planted inputs written by the driver to its work folder
**Target Platform**: Windows (record), Linux and macOS CI (script is portable)
**Project Type**: governance test
**Performance Goals**: under 10 s (the ledger is ~40 MB; one `file(READ)` and a JSON walk to the MG-965 record)
**Constraints**: never edit `specs/965-*`; no product change
**Scale/Scope**: 1 note, 1 driver, 1 registration

## Constitution Check

- Principle I (platforms): portable `cmake -P`. Pass.
- Qt-free core: untouched. Pass.
- Offline default: no network. Pass.
- C++/CMake tooling rule: CMake script, no Python. Pass.
- Spec Kit one home: MG-965 folder untouched; the note lives in this feature's folder. Pass.

## Project Structure

```text
specs/2765-.../mg-965-wording-note.md        note text (FR-001)
tests/governance/r8/mg965_wording_note.cmake driver (FR-003, FR-004), shared with MG-2766 (AC-2)
tests/governance/CMakeLists.txt              registration of backlog.r8_492.ac01
tests/test-audit.tsv                         audit row for the new test (regenerated)
.autonomy/ledger.json                        MG-965 wording note (mg_ledger wording)
```

**Structure Decision**: one driver with arguments `-DNOTE=<file> -DLEDGER=<file> -DID=<MG id> -DWORK=<dir>`, so
MG-2766 registers the same check on the same note.
