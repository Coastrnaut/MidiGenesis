# Implementation Plan: The chord checker names the sevenths it leaves out

**Branch**: `spec/mg-4190-4191` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4191-mg-4191-chord-names-minor-sevenths/spec.md`

## Summary

The cadence checker's chord labeller (src/theory/checkers_harmony.cpp) gets a second, wider naming table: the present
table plus vi7, I7, IV7 (major) and i7 (minor). The wider table names the labeller's output (roman, status labelled)
and chord-map spans written with a chord symbol only. The tie-break keeps the present table and the cadence
vocabulary is unchanged, so every cadence outcome, label root and quality stays the same. A phrase end that is not judged
because it touches one of the four now carries the chord's name as the detail of its `unknown_chord` entry.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), as the rest of mg_core
**Primary Dependencies**: none new; mg_core only (Qt-free)
**Storage**: none (readings are computed on demand; written into check outputs and goldens only)
**Testing**: a core check (MG_TEST_MAIN, tests/r6/theory/cadence), the studio theory check in process through
`wscli::run` (mg_qt_tests), the existing labeller, cadence, seam and theory CLI tests
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: desktop studio with Qt-free core and command line
**Performance Goals**: unchanged (one more map look-up per labelled span)
**Constraints**: no metric value, cadence type, label root or quality, metric registry row or definitions hash changes;
Qt-free core; the frozen theory definitions document is not edited
**Scale/Scope**: one source file (two tables, three call sites), one core check, one command-line test

## Constitution Check

- I Native toolchains: no change. PASS.
- II Local-first, deterministic core: deterministic; mg_core links nothing new. PASS.
- III Modular engines: change stays in the theory checker; readers unchanged. PASS.
- IV Verified MIDI correctness: not touched. PASS.
- V Proportionate verification: tests on the person's way with three planted faults kept as patches, plus the existing tests. PASS.
- VI Honest quality: "unknown" no longer hides a chord the checker read; what is not judged is said plainly. PASS.
- VII Provenance: synthetic test songs only. PASS.

Post-design re-check: unchanged, PASS.

## Readers and stored readings (FR-007)

Listed before any code change. "Changes" is what this feature changes for the reader.

| Reader | Reads | Changes |
|---|---|---|
| labelSpan (src/theory/checkers_harmony.cpp ~729) | the naming table for the label's roman and status | the four: status labelled, roman named (FR-001); root, quality, pitch classes unchanged |
| labelSpan tie-break (~708) | the present table ("can it be named") | none: keeps the present table (FR-005) |
| declaredRoman (~570), chord-map cadence (~848) | the naming table for spans written with a chord symbol | the four are named; the cadence vocabulary check is unchanged, so the phrase end stays not_applicable unknown_chord, now with the name as detail (FR-003, FR-004) |
| realised cadence (~1013) | label status and the cadence vocabulary | a labelled span outside the vocabulary was already not_applicable unknown_chord; now with the name as detail |
| harmonicSpans merging (sameLabel, ~876) and the realised report's `spans` list (labelWord, ~966) | label status, roman, root, quality | merging unchanged (two windows of the same chord had equal labels before and after; different chords differ by root or quality); a span of one of the four reads its name instead of "unknown" in `spans`; starts and ends unchanged |
| metric_seam.cpp cadenceAt (~108) | `spans` starts and ends only | none |
| cadence finding evidence (`labels`, ~1032) | toJson(label) of judged cadences | none: a judged cadence never touches the four (vocabulary unchanged) |
| src/analysis/section_cadence.cpp:55 | label root, quality, reason "empty" | none (FR-005 keeps root and quality) |
| src/analysis/metric_seam.cpp:148 (seam metrics) | realised cadence findings and counts | none: findings and not-applicable counts unchanged; the detail is not read |
| src/theory/checkers_cadence_v2.cpp | wraps checkCadences | detail as above; no value change |
| src/cli/studio/studio_theory.cpp (cadence family) | cadence report JSON | `detail` key appears on not_applicable entries on the four (written only when non-empty, ~1130) |
| tests/r6/theory/cadence/chord_labeller_check.cpp, ambiguous-spans.json | expected status and roman of dev and planted spans | expected none: no planted span is one of the four (applied dominant, dim7 and augmented ties only); T001 confirms |
| tests/r6/theory/cadence/cadence_checker_check.cpp, cadence_modes_check.cpp, cadence_sep1_check.cpp, classifier-table.json | cadence outcomes and not-applicable reasons | outcomes none; a not-applicable entry compared as a whole JSON object would gain `detail` (T001 lists any) |
| tests/r6/theory/cli/goldens (main-01 has unknown_chord entries) | the theory check JSON | any unknown_chord entry on one of the four gains `detail` (T001 lists them with song and tick) |
| tests/r6/seams/seam_metrics_check.cpp, tests/r6/theory/v2/v2_checkers_check.cpp, tests/r6/metamorphic/analyzers/analyzers_check.cpp | seam values, v2 cadence results, analyzer relations | none expected (T001 before-and-after) |
| governance.r6_seam_contract_frozen (tests/r6/seams/seam_contract_frozen.cmake) | sha256 of checkers_harmony.cpp in the seam deviation code map | no longer registered as a test (phase 2 removed it); no deviation entry is written, and the file hash changes. That means: nothing in the build, the gate or CI compares the hash of this file any more; the hash in the old seam deviation code map names the file of its own revision (historical freezes hold at the cited revision only) and is not updated; the seam values themselves stay guarded by tests/r6/seams/seam_metrics_check.cpp |

No metric value changes, so no new metric version is needed (AC-3). Judging cadences on the four would change cadence
values and stays for a later definitions version (spec Out of scope).

## Project Structure

### Documentation (this feature)

```text
specs/4191-mg-4191-chord-names-minor-sevenths/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cadence-not-applicable.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
src/theory/checkers_harmony.cpp                       the wider naming table; label, chord-map naming, n/a detail
tests/r6/theory/cadence/mg4191_seventh_names_check.cpp core check (new; mg_core_tests)
tests/cli/ws_provider/test_mg4191_cadence_names_cli.cpp command-line test (new; mg_qt_tests through wscli::run)
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt   registration (backlog.mg_4191.*)
```

**Structure Decision**: one source file of the checker, one core check, one command-line test.

## Complexity Tracking

No constitution violations.
