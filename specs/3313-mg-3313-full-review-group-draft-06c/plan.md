# Implementation Plan: MG-3313 usage unknown, not zero

**Branch**: `feat/g-runs-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`orch::RequestRecord` (include/midigenesis/orchestration/fullsong_records.h) gets `bool usageReported = false`; its token
counts stay whole numbers but are read only when `usageReported` is true. `writeFullsongRecords` writes each `wire.jsonl`
row's `usage` object as `{"reported": true|false, "input_tokens": n|null, "output_tokens": n|null}`. The existing test
`core.fullsong_records` (tests/core_standalone/fullsong_records_check.cpp) gains the three cases of User Story 1 and a
planted zero-for-unknown row set that its oracle must refuse.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free) | **Primary Dependencies**: none new | **Storage**: run folder files
**Testing**: CTest `core.fullsong_records` | **Target Platform**: Windows, Linux, macOS
**Project Type**: library + records writer | **Performance Goals**: n/a (a few rows) | **Constraints**: no provider,
no Qt in mg_core, other record files byte-identical | **Scale/Scope**: 1 struct field, 1 writer block, 1 test extension

## Constitution Check

Qt-free core: the change is in mg_core and adds no include. Offline: no provider, planted records only. Honest
records: unknown usage stays unknown (Principle on provenance). Spec Kit folder of MG-1134 untouched. Pass (pre and
post design).

## Project Structure

```text
include/midigenesis/orchestration/fullsong_records.h   RequestRecord.usageReported
src/orchestration/fullsong_records.cpp                 wire.jsonl usage object
tests/core_standalone/fullsong_records_check.cpp       usage cases + planted oracle (core.fullsong_records)
```

**Structure Decision**: extend the existing writer and its existing test; no new program or test name.

## Complexity Tracking

None.
