# Implementation Plan: Studio export renders the audio of a given revision

**Branch**: `feat/g-audio-export` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1725-mg-1725-audio-render-and-preview-operator-create/spec.md`

## Summary

`studio export` gets a seventh format, `wav`. The command already finds the version (`--revision` or `--branch`), checks
the targets, writes through the one output function and adds the manifest. The new branch renders the version's score with
the built-in instruments in memory and hands the bytes to the same function.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new; the core's own renderer (`audio::render`, `audio::encodeWav16`, `audio::describe`)

**Storage**: `song.wav` and `song.wav.manifest.json` in the folder the operator names

**Testing**: CTest; a check program on a workspace in memory plus the existing album-export checks

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: command-line studio over the Qt-free core

**Performance Goals**: none beyond the renderer's own speed

**Constraints**: the bytes are those of a direct render in the same build; nothing written on refusal

**Scale/Scope**: one format, one branch in one command, its catalog entry and references

## Constitution Check

- I Native toolchains: C++20, CMake and the Windows preset; no platform code. Pass.
- II Local, offline, deterministic core: the render is offline and repeatable. Pass.
- III Modular engines: the studio command calls the core; the core does not change. Pass.
- Scope of the round: no model, no provider, no download, no new dependency, no music of other people. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
specs/1725-mg-1725-audio-render-and-preview-operator-create/
  spec.md  plan.md  research.md  quickstart.md  tasks.md  contracts/export-wav.md  checklists/
src/cli/studio/studio_album_export.cpp                     format wav, refusals, catalog
tests/cli/studio/album_export/studio_album_export_check.cpp  case render_revision
tests/ (CMake registration beside the other cases of that program)
tests/resources/generated/reference/{cli,interfaces}/, scripts/experiments/studio.py   generated references
docs/cli/README.md                                         one paragraph
```

**Structure Decision**: extend the command that already owns version choice; no new command, file or store.

## Complexity Tracking

None.
