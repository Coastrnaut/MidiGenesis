# Implementation Plan: MG-1136 E31 summary writes null for an empty arm

**Branch**: `feat/mg-1136-1142-kit-daw` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1136-mg-1136-e31-summary-null-empty-arm/spec.md`

## Summary

The E31 analysis in `mg_evidence` averages per-arm values with a helper that turns an empty list into 0. Replace it
with a small Qt-free helper (`tools/evidence/entries/e31_summary.h`) that returns JSON null for an empty list and records
the field in a `no_source` list; the analysis writes that list into `secondary.no_source` only when it is not empty.
Non-empty means use the same mean function, so their canonical bytes do not change. A planted unit test
(`evidence.r8_e31_empty_arm`) covers b63 C1, C2, C3, C5 and byte identity.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_evidence_lib (canonical JSON writer, `mg::Json`), mg::xstats::mean (mg_core)
**Storage**: run folder files written by the entry (result.json, conformance.json); unchanged layout
**Testing**: CTest; new `evidence.r8_e31_empty_arm` (planted unit program); existing `research.r6_e31`, the E31 C++ port test and `evidence.r7_entries_unit`
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: evidence tool (CLI `mg_evidence entry analyze --entry E31`)
**Performance Goals**: none (a few hundred values)
**Constraints**: Qt-free; no frozen record, registered entry text or frozen binary changed; byte identity for non-empty fields
**Scale/Scope**: one entry source file, one new header, one test program, one CMake registration

## Constitution Check

- Qt-free core: the helper is header-only over `mg::Json` and `mg::xstats`; no Qt. PASS
- Offline default, no provider: the analysis reads run folders only. PASS
- Preserve historical fixture hashes: frozen records are not rewritten; byte identity for non-empty fields. PASS
- Tooling is C++/CMake: no Python added. PASS
- Evidence honesty (no fabricated values): a missing value is written as null, not 0. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1136-mg-1136-e31-summary-null-empty-arm/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/e31-summary.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e31.cpp            # uses the helper for every summary mean
tools/evidence/entries/e31_summary.h      # new: meanOrNull + NoSource list
tests/evidence/entries/test_e31_empty_arm.cpp   # new planted test
tests/evidence/entries/CMakeLists.txt     # registers evidence.r8_e31_empty_arm
tests/r6/e31/test_e31_entry.py            # migration equivalence: documented null-for-empty difference (if it runs)
```

**Structure Decision**: follow the E32 precedent (`e32_guards.h` + `test_e32_nonfinite.cpp`): a guard header used by the
entry and by a planted test.

## Complexity Tracking

None.
