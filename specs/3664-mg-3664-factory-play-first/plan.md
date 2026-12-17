# Implementation Plan: Song factory listen-first picks (MG-3664)

**Branch**: `feat/mg-3673-factory-next` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free pick unit reads every song record in a run folder (MG-3659), keeps the clean, delivered songs that have a verified MIDI file, chooses N by the deterministic `farthest-point/1` rule over recorded facts, moves any earlier picks aside, and writes copies, a READ ME, an m3u8 playlist and picks.json into `0 Play first`. CLI: `factory pick RUN [--count N]`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (`factory_record`); std::filesystem for copies and moves
**Storage**: files in `RUN/0 Play first/`; the songs' own folders are only read
**Testing**: `tests/core/test_factory_picks.cpp` (`core.factory_picks`, a planted 30-song run) and `tests/cli/factory_pick.cmake` (`cli.factory_pick`)
**Target Platform**: Windows x64 primary; Linux and macOS through CI
**Project Type**: library + CLI
**Performance Goals**: 400 songs under a few seconds (O(N x candidates) distance updates)
**Constraints**: Qt-free; deterministic (std::stable_sort, no clock, sorted folder order); never deletes; never writes outside the run folder or into MidiGenesis-out (decision 208)
**Scale/Scope**: about 250 lines

## Constitution Check

- Qt-free core: the unit is in src/orchestration. PASS
- No fabricated listening and no quality claims: the READ ME says nobody listened and the numbers are guards. PASS
- Data safety: copies only; earlier picks are moved, never deleted. PASS
- Offline: no network. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3664-mg-3664-factory-play-first/ (plan.md, research.md, data-model.md, quickstart.md, contracts/pick.md, checklists/, tasks.md)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_picks.h
src/orchestration/factory_picks.cpp
src/cli/factory_cli.cpp                 # factory pick RUN [--count N]
tests/core/test_factory_picks.cpp, tests/core/CMakeLists.txt
tests/cli/factory_pick.cmake, tests/cli/CMakeLists.txt
docs/cli/README.md
```

**Structure Decision**: a new orchestration unit beside factory_record and factory_notes.

## Complexity Tracking

None.
