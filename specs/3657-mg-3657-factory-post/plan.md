# Implementation Plan: Song factory post-step (MG-3657)

**Branch**: `feat/mg-3657-factory-post` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3657-mg-3657-factory-post/spec.md`

## Summary

Port the old factory's after-the-call work into the product. A Qt-free judge (`analysis/factory_judge`) measures the
product's own score of a chart with the old judge's numeric checks as named guards and read-back metrics, and makes and
compares riff and hook fingerprints. A Qt-free post-step (`orchestration/factory_post`) extracts the chart from a reply,
runs the MG-3593 chart check, builds the MIDI with the MG-3571 expansion and writer (the same bytes as `midi-export
--dialect`), runs the judge, likeness and the accept/coverage binding check, writes a never-overwritten attempt folder
with `mg.factory.post/1`, and appends a hash-chained `mg.factory.event/1` line. The same module records later events
(join, repair, hand, rebuild, override, render, deliver), derives the song state and checks a song folder against its
events. A thin CLI file adds `midigenesis factory post|event|check`.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang presets build it unchanged).

**Primary Dependencies**: mg_core only: `mgl/chart.h` (readChart, expandChart, writeSmf, toComposition, compileChart),
`mgl/chart_check.h` (checkChart), `core/json.h`, `core/project.h` (sha256Hex, sha256File), `core/platform.h`
(placeNewFile for write-once files), `analysis/corpus.h` (holdout guard).

**Storage**: files in the song folder: `events.jsonl`, `attempt-N/{reply.txt, chart.mgchart, song.mid, post.json,
fingerprint.json}`.

**Testing**: `analysis.factory_judge_*` (mg_core_tests program `factory_judge_check`, synthetic songs, one planted fail and
one planted pass per guard and read-back metric, fingerprint and likeness cases); `cli.factory_post` (CMake script on the
funk-002 dev fixture: MIDI equal to midi-export, planted chart error held with its line, near-duplicate held naming its
match, scratch accept not_applicable, binding missing/mismatch/not strict, attempt 2 kept apart, override event, hand edit
refused, broken chain refused).

**Target Platform**: Windows x64 of record; Linux/macOS dev platforms.

**Project Type**: CLI plus Qt-free library.

**Performance Goals**: one song (about 100 bars, 27 lanes) posted in under 2 s; the judge is linear or near-linear in notes
except the clash scan (bounded by notes alive at once).

**Constraints**: no network, no provider, no child process; mg_core stays Qt-free; no existing output changes (new command
family only); write-once files only.

**Scale/Scope**: songs up to a few thousand notes; catalogues up to 400 songs.

## Constitution Check

| Principle | Check |
|-----------|-------|
| I Native toolchains | Pass: C++/CMake only; no new Python. |
| II Offline, deterministic core | Pass: no network or model call; same inputs give the same post record except the event times; Qt-free core. |
| III Modular, optional integrations | Pass: new command family; nothing else changes. |
| IV Verified MIDI correctness | Pass: MIDI comes from the existing MG-3571 writer; equality with midi-export is tested. |
| V Proportionate verification | Pass: one unit program with planted cases per guard plus one CLI test; targeted tests only. |
| VI Honest claims | Pass: guards are numbers only, read-back never holds, a scratch song never shows accept as a pass, an override is never a pass. |
| VII Provenance, privacy | Pass: every change is an authored event with hashes; dev and synthetic fixtures only; holdout guard on paths. |
| Workflow | Pass: full Spec Kit workflow. |

No violations; Complexity Tracking is empty.

## Project Structure

### Documentation (this feature)

```text
specs/3657-mg-3657-factory-post/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/factory-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/factory_judge.h     # SongView, guards, read-back, fingerprint, likeness (Qt-free)
src/analysis/factory_judge.cpp
include/midigenesis/orchestration/factory_post.h # post-step, events, state, checker (Qt-free)
src/orchestration/factory_post.cpp
src/cli/factory_post_cli.cpp                     # midigenesis factory post|event|check
src/cli/main.cpp                                 # dispatch + usage lines
src/CMakeLists.txt                               # add the CLI file to the midigenesis target
tests/analysis/factory_judge_check.cpp, tests/analysis/CMakeLists.txt
tests/cli/factory_post.cmake, tests/cli/CMakeLists.txt
docs/cli/README.md                               # one section for the command family
```

**Structure Decision**: judge in analysis (it measures a score); the post-step and events in orchestration (they
sequence product steps and write records). The CLI file is separate from the brief/pool CLI that MG-3653 adds in another
slot, so the two meet only at the `factory` dispatch in main.cpp.

## Complexity Tracking

None.
