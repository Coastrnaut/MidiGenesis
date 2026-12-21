# Implementation Plan: Album transition preview and cue sheet

**Branch**: `feat/g-album-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core unit computes the album's cue sheet (order, start, length, gap) from the song versions that `studio album export` uses, and
builds a transition composition: the last seconds of song N, a gap, the first seconds of song N+1, placed by time in seconds on a tempo map
that carries each part's tempo changes. Two new studio commands write them with an export manifest.

## Technical Context

**Language/Version**: C++20, no Qt in the core unit

**Primary Dependencies**: none new (mg_core album store, SMF writer, built-in audio renderer)

**Storage**: none; the album and songs are only read. Outputs go to an existing `--out` folder outside the project

**Testing**: CTest `core.album_cues` (core check program: cue rows, CSV quoting, window cut, tempo carry, channel and program rules,
controller carry, planted faults) and `backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview` (cmake -P through `midigenesis_ws`
on a temporary project); `governance.interface_index`, `governance.r6_test_honesty`; the existing album CLI tests

**Target Platform**: Windows x64 first; Linux and macOS build the same code

**Project Type**: core library and studio command line

**Performance Goals**: an album of 16 songs in well under a second

**Constraints**: existing outputs and goldens byte-identical; offline; deterministic bytes

**Scale/Scope**: one core file pair, one studio file with two commands, two tests

## Design

- `album::cueSheet(const Album&, const std::vector<const Composition*>&, const CueOptions&)` -> rows or `ws.album.cue_track` /
  `studio.usage.gap`. Length = `timeMap.tickToSeconds(max note end)`. Times are rounded to the millisecond once per song (length) and
  start = sum of rounded lengths and gaps, so the written numbers add up exactly.
- `album::cueSheetJson`, `album::cueSheetCsv` (header `position,id,title,start,start_seconds,length_seconds,gap_seconds`).
- `album::transitionPreview(const Composition& a, const Composition& b, const TransitionOptions&)` -> `{Composition song, Json report}`:
  1. Window A = [max(0, LA - tail), LA], window B = [0, min(LB, head)] in seconds; offset of part B = (window A length) + gap.
  2. Target map at 480 ppq: tempo at window start of A at tick 0, A tempo changes inside window A, B's tempo at 0 at part B start, B's
     tempo changes inside window B; each placed at `secondsToTick` of the map built so far.
  3. Every note: start/end seconds clipped to the window, shifted, converted with the target map; length 0 dropped.
  4. Controllers: the last value of each (type, number) before the window start placed at the part start; those inside the window shifted.
     Program changes inside the window kept; the program in force at the window start becomes the track program (A) or a program change at
     part B start (B).
  5. Channels: A tracks keep theirs. A B track keeps its channel when no A track uses it, or when the A track on it has the same program;
     else the lowest free melodic channel; else its channel with the program sent again at part B start. Drums stay on channel 9 with the
     kit sent again when it differs. Track names are prefixed `1: ` / `2: ` with the album position.
- Studio commands (`studio_album_cues.cpp`): `album cue-sheet --out DIR [--gap S | --gaps LIST] [--album-revision T] [--overwrite]` and
  `album transition --from N --out DIR [--tail S] [--head S] [--gap S] [--wav] [--album-revision T] [--overwrite]`. They use the same
  revision choice, output folder and manifest rules as `album export` (copied helpers, existing file unchanged). The manifest is
  `album.cues.manifest.json` / `transition-NN-MM.manifest.json` (schema `mg.studio.export_manifest/1`).

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core (II) | Pass: the core unit uses mg_core only |
| Offline (II) | Pass: no provider, network or process |
| Verified MIDI (IV) | Pass: the test reads the written SMF back and checks note times |
| Old output unchanged (V) | Pass: new commands only; the album and songs are read; no existing file is edited except registries |
| Honest reports (VI) | Pass: the preview is called a preview with the built-in sounds; lengths are note ends, said so |

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/composer/album_cues.h
src/composer/album_cues.cpp
src/cli/studio/studio_album_cues.cpp      (new; studio_core.h declaration, studio_commands.cpp registration)
tests/core_standalone/album_cues_check.cpp
tests/cli/studio/album_cues/album_cues.cmake
tests/cli/CMakeLists.txt, tests/core/... registration
tests/resources/generated/reference/interfaces/interface-index.json (regenerated)
```
