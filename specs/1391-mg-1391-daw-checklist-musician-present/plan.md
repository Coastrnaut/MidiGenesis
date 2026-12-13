# Implementation Plan: The import checklist says what a recorded REAPER import showed

**Branch**: `feat/b1000-io-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The facts of the recorded import live in one committed JSON summary and, as constants, in the exporter that writes the checklist.
A governance test writes a real checklist, reads the facts back from its text and compares them with the summary and with the
guide the summary was taken from.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: `tests/daw/records/reaper-import-2026-12-01.json` (test data; not shipped)

**Testing**: CTest `governance.daw_checklist_record` (written, not run), with four planted changes of the summary

**Target Platform**: all

**Project Type**: desktop application with a command line

**Performance Goals**: none

**Constraints**: song, stems and `stems.json` byte-identical; no claim beyond the record; the installed program reads no
repository file

**Scale/Scope**: one paragraph of text, one small data file, one test program

## Constitution Check

- I: core code only, no Qt. Pass.
- II: no network; the text is constant. Pass.
- III, IV: no musical file changes. Pass.
- V: the test fails when text and summary differ; four planted cases prove that. Running it is left to the final test run. Pass.
- VI (honest results): the text names the older file version, says no person took part, and keeps this export pending. Pass.
- VII: the summary holds no path, name or machine detail. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/export/production_midi.h          # DawImportRecord, recordedDawImport()
src/export/production_midi.cpp                        # the constants and the paragraph in dawImportChecklist
tests/daw/records/reaper-import-2026-12-01.json       # committed record summary
tests/core_standalone/daw_checklist_record_check.cpp  # the comparison and its planted cases
tests/daw/CMakeLists.txt                              # governance.daw_checklist_record
tests/governance/dispositions.json                    # row of the new governance test
docs/lab/reference/production/daw-import-checklist.md # points to the summary
```

**Structure Decision**: beside the other DAW fixtures; no new module.

## Complexity Tracking

No violation.
