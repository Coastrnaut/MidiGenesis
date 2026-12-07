# Implementation Plan: `studio smf dump`, `studio smf diff` and `studio smf write`

**Branch**: `feat/mg-917-919-music-inputs` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/917-mg-917-studio-smf-dump-and-diff/spec.md`

## Summary

Three songless studio commands over a new Qt-free core module that reproduces the experiment scripts' SMF event model
on top of the core reader `readSmf`: dump (smf.py read/notes/maps), diff (smf.first_difference and the e07 compare
with drop-report coverage) and write (smf.write, the e64 rebuild, validity smf_bytes, e59 write_smf). Equivalence is
proven on development, synthetic and planted inputs against pinned values produced once by the Python oracles.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 only as the one-off oracle run recorded in
equivalence.md
**Primary Dependencies**: mg_core (`midigenesis/midi/smf.h` readSmf, `core/json.h`, `core/project.h` sha256Hex),
mg_studio_cli (studio command registry)
**Storage**: files named on the command line; committed fixtures under tests/fixtures/r7/smf
**Testing**: mg_core_tests cases `r7_smf_dump`, `r7_smf_write` (CTest core.r7_smf_dump, core.r7_smf_write); cmake -P
scripts cli.r7_smf and cli.r7_smf_write against midigenesis_studio_core and midigenesis_ws
**Target Platform**: Windows x64 (primary); Linux builds through the same portable code (no platform calls)
**Project Type**: CLI command family in a native desktop application
**Performance Goals**: a 5-minute development song dumps in well under a second; no explicit target (spec
Clarifications)
**Constraints**: Qt-free core; deterministic output (integer arithmetic, std::to_chars); no absolute paths in output;
never registered inputs
**Scale/Scope**: files within the reader limits (64 MiB, 256 tracks, 4 million events)

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; the Python oracle run is recorded evidence, not tooling |
| II Offline, deterministic core | pass: no network, no clock, no random draw; core module Qt-free |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | pass: reads through readSmf; writers byte-pinned against the Python writers |
| V Test-first, evidence | pass: four CTests, pinned sha256 values, real-studio fixtures with a regeneration check |
| VI Honest quality claims | pass: the strict reader's refusals of malformed files are listed as a known difference |
| VII Provenance, privacy | pass: output names files by name and sha256 only; no personal data |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/917-mg-917-studio-smf-dump-and-diff/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/smf-cli.md
├── equivalence.md        # oracle script, inputs by class, per-field verdicts, path-map row proposals
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/smf_doc.h     # event model, notes, maps, first difference, writers, compare
src/midi/smf_doc.cpp
src/cli/studio_music_inputs.cpp        # smf dump|diff|write handlers and catalog rows (G3 file)
src/cli/studio_core.h|.cpp             # CommandRow::flags and inputIsFile (command-scoped flags, --input as own file)
src/cli/studio_commands.cpp            # addMusicInputCommands
tests/r7/smf/smf_check.cpp             # core.r7_smf_dump, core.r7_smf_write (registered in tests/core/CMakeLists.txt)
tests/r7/smf/smf_cli.cmake             # cli.r7_smf, cli.r7_smf_write (registered in tests/cli/CMakeLists.txt)
tests/fixtures/r7/smf/                 # real studio SMF of 5 development plans, synthetic files, expected JSON, manifest
docs/lab/reference/cli/command-catalog.md, studio-action-audit.*, scripts/experiments/studio.py api block (generated)
```

**Structure Decision**: one core module beside smf.cpp (it reuses readSmf and keeps the product reader unchanged), one
G3 command file for all music-input commands (MG-917..919), so the G4 analysis group never edits the same file.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| CommandRow::flags | `--notes`, `--maps` take no value for smf dump, but `--notes FILE` is a value option of edit commands | a global flag would break `edit apply --notes` |
| CommandRow::inputIsFile | `--input` opens a song for every other command; dump must read raw bytes of files the import would alter or refuse | a new option name would differ from the plan's `--input` |
