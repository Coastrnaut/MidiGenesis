# Implementation Plan: The louder of two meeting drum hits stays

**Branch**: `feat/mg-4221-louder-hit` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4221-mg-4221-louder-of-two-meeting-drum-hits-stays/spec.md`

## Summary

Two hits of one drum at one place are each moved by a few ticks at random, and the MIDI writer keeps the one that starts later.
This feature adds a header line, `HITS louder`, that keeps the louder one, and a note in the chart check that names each step
where a louder hit is lost today. The expander remembers for every placed note its place before the random shift, its written
loudness and its line. With the line, a pass at the end of the build takes the softer meeting hits out, after all random draws and
before the writer. Without the line that pass does not run, so the notes and bytes stay. The check compares the built notes with
what the writer sounds and names each lost louder hit. The rules versions table grows from 12 to 18.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets), CMake 3.25

**Primary Dependencies**: none new; `mg_core` (src/mgl) stays Qt-free and network-free

**Storage**: N/A (stored results are not rewritten; a new check names a new rules version)

**Testing**: CTest: `core.chart_louder_hit_*` (new), `core.chart_rules_versions_*` (18 versions), `cli.chart_louder_hit` (the user's
way), and the existing byte guards `cli.chart_early_note_bytes`, `core.chart_marks_bytes`

**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged

**Project Type**: library (mg_core) with CLI and MCP front ends

**Performance Goals**: the pass and the note are O(n log n) in the notes of the drum lanes

**Constraints**: no byte, count, exit code or metric result of an existing chart changes; song sheets, request texts and frozen
hashes are not touched; `midi-export` prints nothing new (its standard error is hashed by `cli.chart_early_note_bytes`)

**Scale/Scope**: one header line, one note code, six rules versions, seven made-up fixtures with 140 golden hashes

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | How this plan meets it | Result |
|---|---|---|
| I. Native toolchains | C++ and CMake only; the CLI test is a `cmake -P` script | pass |
| II. Local-first, deterministic core | the chart text alone decides; the line removes a dependence on SEED | pass |
| III. Modular engines | the change stays in src/mgl; the song factory only passes a record's own rules version on | pass |
| IV. Verified MIDI correctness | golden hashes written by the program before the change, for 20 SEEDs per fixture; every existing fixture too | pass |
| V. Proportionate, honest verification | the five tests of the ruling, each with a planted fault as a patch outside the source | pass |
| VI. No unsupported claims | the spec does not claim that songs sound better; the note only names what is missing | pass |
| VII. Provenance and licence | made-up charts only; the archive comparison keeps counts only | pass |
| Quality gates | rules versions change with the finding list; boxes are left for an independent reader | pass |

Checked again after the design: no violation. Complexity Tracking stays empty.

## Project Structure

### Documentation (this feature)

```text
specs/4221-mg-4221-louder-of-two-meeting-drum-hits-stays/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/chart-hits.md   # the line, the note, the rules versions
└── tasks.md                  # Phase 2 (/speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart.h          # HitPlace, LouderHitLost, ChartDocument::hitsLouder, ReadOptions/ExpandOptions::hitsLine
include/midigenesis/mgl/chart_check.h    # rules /16 to /21, CheckRulesVersion::hits, CheckOptions::hits
src/mgl/chart_reader.cpp                 # the header line
src/mgl/chart_expand.cpp                 # the place of each note; the pass that takes softer meeting hits out
src/mgl/chart_smf.cpp                    # louderHitsLost: what the writer leaves out; compileChart passes the reading on
src/mgl/chart_check.cpp                  # the note, the table of 18 versions
src/mgl/chart_diagnose.cpp               # isMarksNoteCode: check-corpus counts the note apart on a CHART 1 chart
src/orchestration/factory_post.cpp       # a record's own version: check and reading
src/orchestration/factory_reprove.cpp    # the version's `hits` from the table
include/midigenesis/orchestration/factory_post.h
src/ai/factory/factory_join.cpp          # a HITS louder line before SONG belongs to the chart
docs/mgl/chart.md, docs/cli/README.md    # the line, the note, the versions

tests/fixtures/chart_hits/               # seven made-up charts and midi-golden.tsv
tests/mgl/chart_louder_hit_check.cpp     # modes louder flam take bytes counts note line planted
tests/core_standalone/chart_rules_versions_check.cpp  # 18 versions, records of every older one
tests/cli/chart_louder_hit.cmake         # midi-export and studio chart check
tests/cli/chart_check_corpus_rules.cmake # the version-1 table with this note keeps its bytes
```

**Structure Decision**: the facts about a place exist only while notes are placed, so the expander stores them on each built note.
Which hit sounds is decided only by the writer, so the function that finds lost hits sits beside the writer and asks its own note
pass. The note is made by the check, not by the expander, so `midi-export` prints nothing new.

## Complexity Tracking

None.
