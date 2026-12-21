# Implementation Plan: Arpeggio without a chord follows the key's mode

**Branch**: `feat/g-engines-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The arpeggio engine takes its chordless third from the key's scale (minor when the scale has only the minor third).
The generation context gets a switch that keeps the old major third; a plan compile sets it for sound rules 1. The
eight `arp_*` strategies go to version 2. A compiled song in which the new rule could have changed a note carries
`mgl.sound_rules` = `2` and gets one note diagnostic. `studio reproduce` replays a stored song without the mark under
rules 1, and tries rules 1 for a plan file when rules 2 do not match the recording. Contract:
[contracts/sound-rules.md](contracts/sound-rules.md).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` (generators, MGL compiler, replay), `midigenesis`
CLI, `midigenesis_ws` studio CLI | **Storage**: one key in the song's metadata | **Testing**: Qt-free check program
`arp_minor_third_check` (CTest `backlog.mg_3487.ac01_arpeggio_minor_third`), Qt check for stored songs
(`backlog.mg_3487.ac01_stored_song_replay`), plus the catalogue, benchmark, MGL and reproduce suites |
**Target Platform**: Windows x64 of record; Linux and macOS development | **Project Type**: library and CLI |
**Constraints**: deterministic; Qt-free core; no random draw added or removed | **Scale/Scope**: one engine, one
compile option

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic core | Pass: no network, same seed gives the same notes |
| III. Modular engines | Pass: strategy version bumped for a changed output contract |
| IV. MIDI correctness | Pass: pitches only |
| V. Proportionate verification | Pass: planted checks plus existing goldens |
| VI. Honest claims | Pass: an old-rule replay is named, never silent |
| VII. Provenance | Pass: old and new values are listed in tasks.md |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/generators.h       context switch, arpFallbackThird
src/generators/rhythm_arrangement.cpp             the third
src/generators/catalog.cpp                        version 2
include/midigenesis/mgl/compiler.h, src/mgl/compiler.cpp      option, mark, note
src/mgl/diagnostic_registry.cpp, diagnostic_census.cpp        registry rows
include/midigenesis/mgl/replay.h, src/mgl/replay.cpp          option
src/cli/mgl_cli.cpp                               --sound-rules
src/cli/studio/studio_reproduce.cpp               mark, second try, output field, warning
tests/core_standalone/arp_minor_third_check.cpp   new check
tests/cli/studio/reproduce/test_mg3487_stored_arp.cpp         new check (stored song)
tests/catalog, tests/fixtures/catalog_baseline_118.json, tests/resources/generated  regenerated
```

## Complexity Tracking

None.
