# Implementation Plan: Empty lanes and 32-lane layouts

**Branch**: `feat/mg-3580-3584-lane-identity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

Three small pieces: an opt-in import rule that keeps named empty file tracks as empty lanes, a lane-layout declaration of at most 32 lanes in the core lanes module, and tests that pin what already works (save/reopen keeps empty lanes, export writes them, no count limit in validation, lock refusals or role contracts).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (Qt-free): core lanes module (MG-3580), midi SMF reader

**Storage**: none new

**Testing**: section MG-3581 of `lanes_check` (core.lanes); written and compiled, not run (BUILD-1000)

**Target Platform**: Windows x64, Linux, macOS alike

**Project Type**: library

**Performance Goals**: linear in tracks; one extra pass over a file track's events only with the option

**Constraints**: import without the option unchanged byte for byte; MIDI export unchanged

**Scale/Scope**: up to 32 declared lanes; files up to the reader's 256 tracks

## Constitution Check

- II Deterministic: no clock or randomness; IDs from the song's own counter. Pass.
- III Qt-free core: lanes module and SMF reader are in mg_core. Pass.
- Byte-identical outputs: the option is off by default; export not touched. Pass.
- V Tests written, run deferred (BUILD-1000). Pass with that note.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/core/lanes.h         kMaxLanes, LaneSpec, declareLanes
src/core/lanes.cpp
include/midigenesis/midi/smf.h           ImportOptions{keepEmptyLanes}, smfToComposition overload
src/midi/smf.cpp                         the kept empty lane in pass 2
tests/core_standalone/lanes_check.cpp    section MG-3581
```

## Design

1. **Layout** (FR-005). `declareLanes(Composition&, const std::vector<LaneSpec>&) -> Result<std::vector<StableId>>`. Checks first (count <= 32, each program 0..127), then appends, so a refusal leaves the song unchanged. Channel starting value: drum roles (drums, percussion) 9; others the next of 0..15 without 9, counting declared melodic lanes from the existing melodic tracks' count, wrapping. MG-3582 assigns the real channels at export.
2. **Import** (FR-003, FR-004). `smfToComposition(smf, report, ImportOptions)`; the old two-argument function calls it with defaults. In pass 2, remember the number of score tracks before each file track; after it, if the option is on, the file is format 1, the track index is at least 1, the track has a name and no score track came from it, append an empty lane: channel and program from that track's first program change if any (byChannel entry), else the first channel with a role mark, else 0; role from the role mark of that channel, else the name when it is a role name, else from the channel (9 → drums) else other; engine "import"; new ID.
3. **No-limit tests** (FR-006): validation of a 32-lane song has no error; 32 locked lanes all changed → refused with "and 24 more".

## Complexity Tracking

Nothing to justify.
