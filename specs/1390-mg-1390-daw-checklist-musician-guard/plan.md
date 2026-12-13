# Implementation Plan: Leave muted tracks out of the exported song file

**Branch**: `feat/b1000-io-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The exporter keeps building the complete song in memory, because stems and clips are cut from it by track position. Only the file
that is written changes: with `--exclude-muted` a filtered copy without the muted tracks is written as the song file.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the export folder (`<name>.mid`, `stems/`, `clips/`, `stems.json`, `daw_import_checklist.md`)

**Testing**: CTest `cli.midi_export.exclude_muted_song_file` (written, not run), the unit test `test_production_midi` and the
independent reader `mg_oracle_smf`

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with a command line

**Performance Goals**: none; one extra copy of the event lists only when the option is on

**Constraints**: default exports byte-identical; `stems.json` stays version 3; Qt-free core

**Scale/Scope**: one function in the exporter, one oracle rule, the export documents

## Constitution Check

- I (native toolchains, Qt-free core): core code only, no Qt. Pass.
- II (offline, deterministic): no network; the filter keeps the track order. Pass.
- III, IV (modules, MIDI correctness): the file stays SMF format 1 with the same conductor track and end time. Pass.
- V (test first): the test is written with a planted muted track; running it is left to the final test run. Pass.
- VI (honest results): counts in the checklist come from the written file. Pass.
- VII (privacy, provenance): no new data is stored. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/export/production_midi.h   # songFileSmf, songFileReport
src/export/production_midi.cpp                 # filter, reasons, refusal, checklist text
tests/cmake/midi_export_exclude_muted.cmake    # cli.midi_export.exclude_muted_song_file
tests/generators/CMakeLists.txt                # registration
tests/unit/test_production_midi.cpp            # the expected song track count with the option
tests/oracles/fileformat/production.cpp        # place of a kept track in a filtered song file
docs/lab/reference/production/*.md, docs/cli/README.md
```

**Structure Decision**: extend the existing exporter; no new module.

## Complexity Tracking

No violation.
