# Implementation Plan: `studio analyze form-score` (MG-920)

**Branch**: `feat/mg-920-923-analysis-outputs` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

A byte-level SMF view in the core reproduces scripts/experiments/smf.py (`read`, `notes`, `metre_map`); the E02
segmentation (`bar_vectors`, `segment`, `canon`, `form_score`) is ported to src/analysis/structure_adherence.cpp with
the same constants and the same float-addition order (CPython 3.12 compensated `sum`, header py_sum.h). A new studio
command file reads `--input`, parses `--target` and prints the result through the mg.studio.cli/1 envelope for both
hosts. Equivalence with e02 is shown on development and synthetic SMF files by a mechanical per-field comparison and is
pinned as expected-value fixtures computed by the old Python (an independent oracle) that the CLI test compares with.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 (`python -I`) only to produce the oracle fixtures from
the unchanged e02 code during the equivalence step
**Primary Dependencies**: mg_core (core Json canonical dump, sha256), studio CLI library mg_studio_cli
**Storage**: none (result on stdout); oracle fixtures under tests/fixtures/r7/form_score/
**Testing**: `core.r7_form_score` (mg_core_tests program on hand-built SMF bytes with hand-computed expectations),
`cli.r7_form_score` (cmake -P script: real `studio snapshot` of the 5 genre fixtures and their flat ablations, then
`studio analyze form-score` on both hosts, compared with the e02 oracle fixtures; refusals)
**Target Platform**: Windows x64 (Linux later through L1-L4; nothing platform-specific added)
**Project Type**: core analysis + CLI command
**Performance Goals**: O(bars^2 x 16) per song; under 0.1 s for a 200-bar song
**Constraints**: Qt-free core; offline; deterministic; no clock/host/path in output; no R6-004 or holdout input
**Scale/Scope**: about 350 lines C++, 250 lines of tests

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only to compute oracle values from the unchanged e02 code |
| II Offline, deterministic core | pass: no network, no clock, no randomness; Qt-free |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | pass: reader follows smf.py exactly; tested on real studio SMF output and planted bytes |
| V Test-first, evidence | pass: two CTests, oracle fixtures, equivalence log |
| VI Honest quality claims | pass: constants fixed and reported; no score without a target |
| VII Provenance, privacy | pass: file name and sha256 only |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/920-mg-920-studio-analyze-form-score/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, equivalence.md
├── contracts/form-score-cli.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/smf_view.h, src/analysis/smf_view.cpp   # smf.py reader semantics (shared with MG-921)
include/midigenesis/analysis/py_sum.h                                 # CPython 3.12 float sum
include/midigenesis/analysis/structure_adherence.h                    # formBarVectors, formSegment, formCanon, formScore
src/analysis/structure_adherence.cpp
src/cli/studio_analyze_form_score.cpp                                 # command, schema, catalog row
src/cli/studio_core.h, src/cli/studio_commands.cpp                    # registration (one line each)
tests/r7/analysis_outputs/analysis_outputs.cmake                      # G4 test registrations (included once)
tests/r7/analysis_outputs/form_score_check.cpp                        # core.r7_form_score
tests/r7/analysis_outputs/form_score_cli.cmake                        # cli.r7_form_score
tests/fixtures/r7/form_score/                                         # flat ablations of the genre fixtures, oracle JSON
docs (generated): command catalog, studio action audit, studio client api block
```

**Structure Decision**: the segmentation sits beside the existing structure-adherence code as the round plan names;
the SMF view is its own small core unit because MG-921 reads realised SMF the same way; tests for the whole G4 group
share one included cmake file so the group touches tests/CMakeLists.txt once.

## Complexity Tracking

None.
