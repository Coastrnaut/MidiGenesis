# Implementation Plan: Native offline `mg_evidence sources check` (MG-1017, F36)

**Branch**: `round8/mg-1015-1017-crosswalk` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1017-mg-1017-native-offline-mg-evidence-sources/spec.md`

**Implementation gate**: implement starts only after the lead reports MG-1013 (research-tools build option) done and
its branch is merged into this one; specify..analyze run now.

## Summary

Add one `mg_evidence` command group `sources` with the verb `check`: a C++ port of citations.py's keys, recount and
cache checks, with the counting rule as embedded JSON data, plus a claims map and a `--public` redaction pass. Tests
are fixture-fed (planted roots) C++/CMake tests under `tests/evidence/sources/`, including an equivalence test that
runs citations.py with `python -I` on the MG-663 planted roots, and a caller/disposition record with its check.

## Technical Context

**Language/Version**: C++20 for the command (in `mg_evidence_lib`); CMake 3.25+ for embed and checks.

**Primary Dependencies**: mg_evidence's existing command framework (`Command`, `Args`, `EvidenceError`, JSON via
`mg::Json`, `files.h` helpers, sha256 from mg_core); no new library.

**Storage**: read-only inputs (bibliography.bib, sources.json, SOURCES.md, manuscript.md,
evidence/literature/C##.json and review-*.json, evidence-register.json); optional `--out-dir` outputs.

**Testing**: CTest `evidence.r8_sources_keys`, `_recount`, `_claims`, `_privacy`, `_equivalence`,
`_dispositions`, `_no_network`.

**Target Platform**: Windows x64 (record), Linux/macOS (CI).

**Project Type**: CLI tool (research tooling inside mg_evidence).

**Performance Goals**: the planted roots finish in seconds; no target beyond the 300 s test timeout.

**Constraints**: offline (no network library: `mg_assert_qt_free(mg_evidence)` already refuses one at configure;
`evidence.r8_sources_no_network` reads the link closure of mg_evidence to prove it), read-only paper folder,
deterministic output, Qt-free, built only with MG-1013's research-tools option ON.

**Scale/Scope**: about 700-900 lines of C++ (sources.cpp/.h), 1 data file, about 6 small fixture roots, 7 tests.

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++/CMake; Python only as the existing oracle until X06. |
| II Offline deterministic core | PASS | No core change; output sorted and path-relative. |
| III Safe integrations | PASS | No network; redaction for public views. |
| V Test-first evidence | PASS | Golden hand dataset, planted negatives, equivalence with the historical tool. |
| VI Honest claims | PASS | Historical goldens untouched; method mismatch reported, not hidden. |
| VII Provenance/privacy | PASS | `--public` redaction with counted marks. |
| Qt-free mg_core | PASS | No Qt; mg_evidence guard holds. |
| Research boundary | PASS | No docs/lab/paper edit; research owns dispositions as data. |

## Project Structure

### Documentation (this feature)

```text
specs/1017-mg-1017-native-offline-mg-evidence-sources/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/sources-check.md, checklists/, tasks.md
```

### Source Code (repository root)

```text
tools/evidence/
├── sources.h, sources.cpp        # new: the `sources check` command (keys, recount, cache, claims, redaction)
├── sources/rule-v1.json          # new: counting rule data (embedded)
├── commands.cpp                  # +1 line: register sourcesCommands()
└── CMakeLists.txt                # +sources.cpp in mg_evidence_lib (inside the research-tools option of MG-1013),
                                  #  embed rule-v1.json as a generated header
tests/evidence/sources/           # new
├── CMakeLists.txt
├── fixtures/                     # hand roots: recount-golden, claims, privacy (and their goldens)
├── dispositions.tsv              # caller/disposition record
├── sources_check_test.cmake      # keys, recount, claims, privacy cases (cmake -P driving mg_evidence)
├── equivalence_test.cmake        # native vs citations.py on the MG-663 planted roots
└── dispositions_check.cmake      # callers exist at the named lines
tests/evidence/CMakeLists.txt     # +1 include line
```

**Structure Decision**: the command lives with the other mg_evidence commands (same envelope, exit codes, tests
style); data and tests are new files. citations.py, tests/r6/paper/citations and release.cpp stay unchanged.

## Complexity Tracking

No violations.
