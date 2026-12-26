# Implementation Plan: The kit's key map finds a lane by name, code or number, never by words

**Branch**: `feat/mg-4837-4839-true-texts` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4847-mg-4847-keymap-lanes-by-number/spec.md`

## Summary

One lookup in the core's sound guards is replaced; the review scripts get the same one. The two commands give a reason when the map belongs to the other dialect.

## Technical Context

**Language/Version**: C++20; Python 3 for the existing review scripts

**Primary Dependencies**: none new; `mgl/chart.h` (dialect tables), no Qt

**Storage**: none; key maps are read, never written

**Testing**: CTest: `analysis.must_sound_lane_lookup` (new), `analysis.must_sound_*`, `cli.sound_parity`, `cli.factory_post`

**Target Platform**: Windows x64; the same code on Linux and macOS

**Project Type**: library and command line

**Performance Goals**: the lookup runs once per track in the absolute check, not once per note

**Constraints**: offline, deterministic; results of songs with exact names stay equal

**Scale/Scope**: at most 27 lanes and 128 keys

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | pass: no platform code |
| II Local-first | pass: files only, nothing sent |
| III Modular engines | pass: `mg_core` stays free of Qt; the program's tables have one source |
| IV MIDI correctness | pass: no note is touched |
| V Proportionate verification | pass: one new core test, four parity cases, plants |
| VI Honest quality | pass: a wrong map can't give "pass" |
| VII Provenance | pass: test maps are made up; no measured kit data is added |

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/lane-lookup.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

- `src/analysis/must_sound.cpp`, `include/midigenesis/analysis/must_sound.h`: `LaneFinder`, `keymapUnused`, `soundStatus`
- `src/cli/studio/studio_sound.cpp`, `src/orchestration/factory_post.cpp`: the reason
- `scripts/experiments/review/review_evidence.py`: `keymap_lane`
- `tests/analysis/must_sound_check.cpp`, `scripts/experiments/review/tests/{silent_keys,sound_parity}_test.py`
- `docs/cli/README.md`: how a lane is found

**Structure Decision**: the lookup stays private to the sound guards. MG-4576 can lift it into the header when it needs it.

## Complexity Tracking

Nothing to justify.
