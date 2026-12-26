# Implementation Plan: range check before rendering (MG-4576)

**Branch**: `spec/chart-language-n` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The judge's range list becomes one shared list. A function compares the built song with it and, if given, with a key map, and adds findings to the list of chart warnings. It needs no other open feature: `CHART 4`
(MG-4586, MG-4501) isn't touched, and the place function and the list are made here if MG-4575 hasn't joined yet.

## Technical Context

**Language/Version**: C++20 as set by the CMake presets

**Primary Dependencies**: none new; `mg_core` stays free of Qt

**Storage**: none new

**Testing**: CTest: core checks and the suites named in tasks.md

**Target Platform**: Windows x64 for runs of record; Linux and macOS in CI

**Project Type**: core library with command line, MCP server and Qt studio

**Performance Goals**: none; the work grows with the number of notes, as today

**Constraints**: byte-identical songs where the spec asks for it

**Scale/Scope**: MGChart checks

## Constitution Check

| Principle | Result |
|---|---|
| II Qt-free, deterministic core | Met: the change is in the core and has no random part |
| III modules, offline | Met: no provider, no network |
| IV verified MIDI, locks | Met: locked notes and tracks are never changed |
| V proportionate verification | Met: focused tests with planted faults, one batch gate for the part |
| VI honest claims | Met: no claim that the result sounds better; listening is separate |
| VII provenance, licence | Met: examples are synthetic |

Checked again after the design: no violation to justify.

## Design

1. **One list.** The ranges of `makeFunk` in `src/analysis/factory_judge.cpp` move to `src/analysis/lane_ranges.cpp`; the judge's profile reads them
   there. `judgeConstantsSha256` must give the same hash.
2. **Check.** `rangeFindings` in the same file takes the notes that the MIDI writer keeps (`soundingNotes`, taken out of `src/mgl/chart_smf.cpp`, which then calls it) after mutes, `over`, TAKE and
   transposition, and an optional `sound::Keymap`. It groups by lane, side and kind. Drum lanes are skipped for the instrument range.
3. **Key states.** Three: sounds, silent, not tested. `keyState` in `src/analysis/must_sound.cpp` calls a key silent when the lane has no `probed`. The
   new check doesn't: without `probed`, a key that didn't sound is not tested. `studio sound check` and `factory post` keep `keyState` as it is.
4. **Finding the lane in the map.** A new function `keymapLaneFor`: exact lane code, else exact track name, else equal lane number (the digits before
   the first space of the dialect's track name and of the map's lane name; a `LANE` line's `name=` isn't read). Two map lanes with that number, or none: not checked. `laneFor`, which compares
   words, isn't used here and isn't changed.
5. **Dialect of the map.** Count the map's lane names that are exactly the track names of each dialect. More of the other one: say so, and don't use the
   map. Lane 11 is the chord guitar in funk and a synth bass in industrial, so numbers alone would mislead.
6. **Kit.** The map's `sources.kit_file.sha256` names the kit; the reader accepts `sources` today. `--kit FILE` hashes the given file. Different: the
   map isn't used. No `--kit`, or no hash in the map: used, with the line "not compared". `--kit` without `--keymap` is a usage error.
7. **Place.** The bar of `hit.written`, the tick of the note's own written step before swing, looseness and `late=`. For a layered or derived note its `later=` is in it.
   Fields by ruling 301: `lane`, `section`, `section_bar`, `song_bar`, `places` (here the number of song bars concerned). `songViewFromChart` gives sounding starts only,
   so it isn't used for the place. A TAKE note has its start there. The place function goes to `src/mgl/chart_places.cpp`; if MG-4575 has joined, its
   function is used.
8. **Commands.** `chart lint` and `midi-export` take `--keymap FILE` and `--kit FILE`. Neither has these options today. `chart lint` counts its
   arguments (`src/cli/chart_identity_cli.cpp`); `midi-export` has its options in three places in `src/cli/main.cpp`: the option table, the help
   text and the usage check. Map and kit are read before the song is written. The export prints the lines after its last
   `fail`, once the song is written, and only with a finding or a map. `--reader-check` with either option is a usage error.
9. **Not stored.** The findings go to the two commands only: not to the list of chart problems, the check with its rules version, the factory's records or
   the count of `--strict-warnings`.
10. **Codes**: `chart.range.instrument`, `chart.range.kit_silent`, `chart.range.kit_untested`. `chart.range.*` is used for errors in the written text so
    far (`chart.range.midi_note`, `chart.range.tempo`); from here on it holds warnings too (lead). T001 looks for readers that take the prefix for an error,
    and for readers and tests of what the two commands print.
    The lines on lanes, kit and map are notes.

## Project Structure

```text
src/analysis/lane_ranges.cpp          new: list and check
src/analysis/factory_judge.cpp        reads the list
src/analysis/must_sound.cpp           keymapLaneFor beside laneFor
src/mgl/chart_places.cpp              place function (new, if MG-4575 hasn't made it)
src/cli/chart_identity_cli.cpp        chart lint
src/cli/main.cpp                      midi-export
docs/mgl/chart.md                     ranges and key map
tests/analysis/mg4576_range_check.cpp
```

**Structure Decision**: in the analysis library, beside the judge and the key map; the commands join both libraries already.

## Risks

- A renderer can play a written note elsewhere. The map speaks about written keys, so nothing is worked out here.
- An older map without tested keys now says "not tested" for much. That is right; the message tells it.
- The way in which `studio sound check` finds lanes misses the chord guitar when a map names lanes by codes. That is MG-4847, not part of this feature.
