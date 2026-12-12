# Implementation Plan: 42-entry crosswalk (MG-1015, F31-A)

**Branch**: `round8/mg-1015-1017-crosswalk` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1015-mg-1015-42-entry-crosswalk/spec.md`

## Summary

Commit one reviewed, plain-text crosswalk with a row for each of the 42 registered Round 6 entries (purpose, proposed
disposition, kept invariants, successor, historical refs, call provenance, research approval = pending), a CMake
script check that holds it equal to the registration files and answers "may this id retire?", a planted self-test
of every refusal, and a small Qt-free C++ test that proves the recorded call-log difference refuses a configuration
or program mismatch (R8F31-AC01, AC03). No entry code, registration file or `scripts/experiments/**` changes.

## Technical Context

**Language/Version**: CMake 3.25+ script mode (the repository minimum) (`cmake -P`, `string(JSON)`) for the data check; C++20 (MSVC, GCC,
Clang) for the call-provenance test.

**Primary Dependencies**: `mg_evidence_lib` (tools/evidence; Qt-free, links mg_core and mg_ledger_lib) for
`mgevidence::entries::callLogDifference`; Git (optional, for commit reachability).

**Storage**: one tab-separated text file `tests/evidence/entries/crosswalk/entries.tsv` (UTF-8, LF in the repo).

**Testing**: CTest: `evidence.r8_crosswalk` (check on the committed file), `evidence.r8_crosswalk_selftest` (planted
crosswalks), `evidence.r8_call_provenance` (C++ unit test). One recorded mutation run (FR-012).

**Target Platform**: Windows x64 (record), Linux and macOS (CI); the CMake checks have no platform code.

**Project Type**: repository data plus test tooling.

**Performance Goals**: each test well under its 120 s timeout (the check reads two JSON files and 43 lines).

**Constraints**: offline; never reads `out/` or the holdout; no registered run, provider or `real_validation`;
data only (FR-013); no `;`, tab or `[`/`]` inside fields (FR-015, CMake list safety).

**Scale/Scope**: 42 rows, 16 columns; 3 tests; 5 new files plus a one-line include.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | CMake + C++20 only; no Python tooling added (CLAUDE.md C++-first rule). |
| II Offline deterministic core | PASS | No core change; the check is offline and deterministic. |
| III Safe integrations | PASS | No provider, no network, no download. |
| IV Verified MIDI | N/A | No MIDI path touched. |
| V Test-first evidence | PASS | Self-test planted negatives and the call-provenance case are written before the data and checked to fail first; mutation run recorded. |
| VI Honest claims | PASS | Dispositions are proposals marked pending; no approval is invented; run status uses repository facts only. |
| VII Provenance/privacy | PASS | Historical refs are commits and hashes; no private locators (no MidiGenesis-out paths) in the file. |
| Qt-free mg_core | PASS | Test links mg_evidence_lib only. |
| Paid window / holdout | PASS | Nothing reads out/ or out/r6-holdout; E43/E63 rows are data only. |

## Project Structure

### Documentation (this feature)

```text
specs/1015-mg-1015-42-entry-crosswalk/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/crosswalk-check.md
├── checklists/
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
tests/evidence/entries/
├── CMakeLists.txt                     # +1 include line (crosswalk/CMakeLists.txt)
└── crosswalk/                         # new, owned by MG-1015 (S8 first writer)
    ├── entries.tsv                    # the 42-row crosswalk (data)
    ├── crosswalk.cmake                # check + retirement query (cmake -P)
    ├── crosswalk_selftest.cmake       # planted crosswalks, expected refusals
    ├── test_call_provenance.cpp       # R8F31-AC03 hand-written cases
    └── CMakeLists.txt                 # registers the three tests
```

**Structure Decision**: everything lives in a new `tests/evidence/entries/crosswalk/` folder. It is disjoint from
MG-1016 (`tests/evidence/entries/m*`), from S9 (`tools/evidence/**` non-entry) and from entry code; the only shared
edit is one include line in `tests/evidence/entries/CMakeLists.txt`.

## Complexity Tracking

No violations.
