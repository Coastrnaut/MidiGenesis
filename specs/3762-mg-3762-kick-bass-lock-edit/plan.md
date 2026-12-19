# Implementation Plan: kick/bass lock as an edit that never drops notes

**Branch**: `feat/mg-3743-3763-genre-gen` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core function `gen::lockBassToKick` moves in-window bass onsets onto kick onsets and keeps every note. A new
CLI command `midigenesis kick-lock` opens a MIDI file, a project or (with `--dialect`) a chart, locks the named bass
track to the named drum track's kicks, prints the before/after report and writes `.mid`, `.mgproj` or `.mgchart`
(through the MG-3714 importer and its self-check).

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/generators/rhythm_guide, src/mgl chart reader/expander/importer); CLI main.cpp
**Testing**: new `core.kick_lock_mg3762` (core function on planted notes: AC-1..AC-3, nearest-wins, order kept, end
kept, determinism); new `cli.kick_lock_mg3762` (cmake script: planted MIDI via the CLI's own MGL compile, refusals,
`.mgproj` and `.mgchart` outputs, JSON report)
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: only the bass track changes; byte-identical reruns; nothing written on refusal
**Scale/Scope**: one header function, one source function, one CLI command, two tests, CLI usage text and docs/cli

## Constitution Check

- I C++/CMake: PASS. II Qt-free deterministic core: PASS. IV MIDI correctness: note count, pitches, velocities and
  other tracks unchanged, asserted by tests: PASS. V own tests plus the CLI suite: PASS. VI the report counts onsets
  only, no quality claim: PASS. VII planted fixtures only: PASS.

## Project Structure

```text
include/midigenesis/generators/rhythm_guide.h  KickLockOptions, KickLockReport, lockBassToKick
src/generators/textures/rhythm_guide.cpp       lockBassToKick
src/cli/main.cpp                               cmdKickLock, option table row, usage line
tests/core_standalone/kick_lock_check.cpp      core.kick_lock_mg3762
tests/cli/kick_lock.cmake                      cli.kick_lock_mg3762
docs/cli/README.md                             kick-lock section
```

## Design

1. Kicks: drum-track notes whose pitch is in the kick set (default {35, 36}), onset times de-duplicated and sorted.
2. Bass notes sorted by (start, pitch) with their original indices. Candidates: for each kick k, the bass notes with
   |start - k| <= window that are not already on any kick; the nearest (ties: earlier) is chosen. A bass note chosen by
   two kicks goes to the nearer kick (ties: earlier kick).
3. A chosen move is applied only if the new start stays strictly after the previous bass onset and strictly before the
   next bass onset (order unchanged). New duration = old end - new start when >= 1, else unchanged.
4. Report: bass notes, onsets on a kick before/after, moved list (index, from, to).
5. CLI: `kick-lock SONG --bass NAME --drums NAME [--window TICKS] [--kick-pitches A,B] [--dialect funk|industrial]
   [--json] --out OUT`. Chart input: readChart + expandChart + writeSmf, opened as a song; lane codes resolve to the
   lane track names. Chart output: compositionToSmf -> importMidi(dialect); refusal -> exit 5, nothing written.

## Complexity Tracking

None.
