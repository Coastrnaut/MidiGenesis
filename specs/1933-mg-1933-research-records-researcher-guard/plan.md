# Implementation Plan: drift markers present and matching; keys check reads the technical report

**Branch**: `feat/g-tooling-checks` (ledger MG-1933) | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

AC-1: a new CMake script test `evidence.r8_drift_markers` runs `mg_evidence tables drift` on planted copies of the real
manuscript (markers from the committed fixture tables) and on the real manuscript as it is; no product change is needed
because the drift check already accepts markers (MG-911). AC-2: `mg_evidence sources check` (tools/evidence/sources.cpp,
part keys) also reads `technical-report.md` when present and adds `report_lines`; a new case `report` of
tests/evidence/sources/sources_check_test.cmake proves it on a planted copy of the keys fixture.

## Technical Context

**Language/Version**: C++20 (sources.cpp), CMake 3.25 script mode (tests) | **Dependencies**: none new
**Testing**: CTest `evidence.r8_drift_markers`, `evidence.r8_sources_report`; existing `evidence.r8_sources_keys`,
`evidence.r8_sources_equivalence` unchanged
**Target Platform**: Windows x64; Linux, macOS CI | **Constraints**: read-only, offline; research files read only
**Scale/Scope**: about 25 lines in sources.cpp, 120 lines of drift test, 40 lines of sources case

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CMake, no Python |
| II Offline, deterministic | Pass |
| V Proportionate verification | Pass: planted copies, each assertion fails on its planted fault |
| VI Honest claims | Pass: real markers are reported, not judged, when the tables of record are absent |
| VII Provenance, privacy | Pass: no research file edited |

Post-design re-check: unchanged.

## Design

### Drift test (tests/evidence/drift_markers/drift_markers_test.cmake)

1. Inputs: `-DEVIDENCE`, `-DREPO`, `-DWORK`. Tables: `tests/r6/paper/drift/fixtures/tables` (results-summary.md,
   topic.md, numbers.md). Hash every table file and the real manuscript first.
2. Planted copy: the real manuscript with a block after `## 5. Results`: `<!-- r6:results-section -->`, one prose line
   without numerals, the two table fragments verbatim, one sentence per inline number built from numbers.md lines
   (`The value is <!-- r6:num ID -->V in this planted row.`), `<!-- /r6:results-section -->`.
3. DRF-017: copy → exit 0, outcome clean, coverage.ratio 1, warnings empty, regions {numbers 19, tables 2}.
4. DRF-031: copy with `-->0.123 in this planted row` → `-->0.124 ...` → outcome drift.
5. DRF-032: copy with the topic row `| E07 | support | 0.500 |` → `0.501` → outcome drift.
6. DRF-030: the real manuscript: no `<!-- r6:` text → clean, ratio 0, warning `no r6 marker in the manuscript`;
   otherwise print `DRF-030 real manuscript has <n> markers (not judged: tables of record are not committed)`.
7. DRF-018: hashes unchanged. Ends `r8_drift_markers: OK checks=<n>`, or FATAL_ERROR after `FAIL drift_markers: ...`.

### Keys (tools/evidence/sources.cpp)

1. `technical-report.md` is optional: read through the same Inputs reader only when the file exists.
2. The line scanner becomes a function over (text, line map); the manuscript fills `found`, the report fills
   `foundReport`. Rows are the union of ids; `lines` from the manuscript (empty list when none); `report_lines` added
   only when the id occurs in the report. Status rules unchanged, computed once per id.
3. With no report, the output is byte-identical (no new field, same order).

### Sources case `report`

Copy fixtures/keys to WORK/report, remove the manuscript line that names `2402.00002`, write a technical report with
`arXiv:2402.00002` on line 2 and `arXiv:2501.99999` on line 3. Expect row arxiv 2402.00002: status ok, lines [],
report_lines [2]; row arxiv 2501.99999: status missing, report_lines [3]; keys status fail.

## Project Structure

```text
tools/evidence/sources.cpp                                  # report reading, report_lines
tests/evidence/sources/sources_check_test.cmake              # + CASE report
tests/evidence/sources/CMakeLists.txt                        # + report in the case list
tests/evidence/drift_markers/drift_markers_test.cmake        # new
tests/evidence/drift_markers/CMakeLists.txt                  # new: evidence.r8_drift_markers
tests/evidence/CMakeLists.txt                                # + include of drift_markers
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # + two rows
```

Contract: [contracts/keys-report.md](contracts/keys-report.md).
