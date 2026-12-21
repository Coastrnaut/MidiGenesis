# Implementation Plan: The transform report names transposed notes that leave the key

**Branch**: `feat/g-engines-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

One pure helper compares each moved note with the key before and after the move and writes one sentence. The motif
answer report and `studio edit apply` print it. No note, exit code or refusal changes.

## Technical Context

**Language/Version**: C++20. **Dependencies**: none new. **Storage**: none.
**Testing**: CTest `backlog.r8_006.ac01`. **Platform**: Windows x64 primary; Linux and macOS build the same code.
**Constraints**: mg_core without Qt; reports without such a note stay byte-identical.
**Scale**: linear in the moved notes.

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free core | Pass: the helper is in the core generators library |
| Offline default | Pass: no network |
| Compatibility | Pass: the warnings are added only when a note leaves the key; no schema change (`warnings` exists) |
| Spec Kit and tests | Pass: planted cases with and without a note outside the key |

No violation before or after the design.

## Project Structure

```text
include/midigenesis/generators/motif_develop.h   RelationReport::warnings, MovedNote, leftKeyWarning
src/generators/motif_develop.cpp                 helper, answer(), relationReportText()
src/cli/studio/studio_edit.cpp                   one warning per transposing operation
tests/cli/studio/edit/test_mg2279_left_key.cpp   both reports
```
