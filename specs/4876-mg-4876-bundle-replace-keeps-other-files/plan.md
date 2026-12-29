# Implementation Plan: Replacing a song bundle never removes the person's other files

**Branch**: `feat/mg-4876-bundle-keeps-other-files` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

One function lists what a bundle folder holds besides the bundle. `exportBundle` asks it before it writes, under the lock right before the two
folder moves, and once more before the old folder is removed. The studio and `studio export` ask it before their question and their dry run.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the replace of MG-1041 (`src/export/package.cpp`, `src/export/bundle_recovery.cpp`)

**Storage**: the bundle folder and its `manifest.json`

**Testing**: CTest: `export.bundle_safety` (real folders), `cli.output_never_input` (real binary), `core.r6_studio_export_manifest`,
`test_recovery_messages` (offscreen window)

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: core library with command line and desktop window

**Performance Goals**: one listing of the folder per check; a bundle has tens of files

**Constraints**: a replace without other files gives the same bytes, output and exit code

**Scale/Scope**: one new function, three callers of the exporter

## Constitution Check

- Atomic, validated writes: strengthened; the refusal comes before the first write. Pass.
- Qt-free core, no network, no provider. Pass.
- Tests with planted faults. Pass.
- The specs folder of MG-1041 is not changed (state pass); its limit about own files is lifted here. Pass.

Checked again after the design: no change.

## Design

1. `src/export/bundle_recovery.cpp` `otherFiles(folder)`: walks the folder without following links. It enters a folder only when the bundle has
   files there; any other folder is one entry. `otherFilesError` makes the refusal.
2. `src/export/package.cpp` `exportBundle`: the check before the staging folder is made, before the "already exists" refusal; the check under the lock
   before the first move; the moved folder is removed only when the list is empty, otherwise the existing sentence of MG-1041 names it.
3. `include/midigenesis/export/package.h` `otherFilesInBundle(parent, name)`: the names as text for callers outside the exporter.
4. `src/cli/studio/studio_album_export.cpp`: refuses before `--overwrite` is mentioned, in a dry run too.
5. `src/gui/mainwindow.cpp`: no question; the exporter refuses and `src/shell/recovery.cpp` gives the sentence. The question loses the words about own files.

## New wording for the owner

| Where | Text |
|---|---|
| `export`, exit 6 | `error: [bundle.other_files] 'Song' also holds files that the export did not make: 'vocal.wav'; nothing was changed. Move them out of that folder, or choose another folder or name` |
| `studio export --format package` | `the bundle 'song' also holds files that the export did not make: 'vocal.wav'; nothing was changed. Move them out of that folder, or choose another folder` |
| studio, status line | `The folder Song also holds files that the export did not make: 'vocal.wav'; nothing was changed. Move them out of that folder, or choose another folder.` |
| studio, question | `A bundle named Song already exists in FOLDER. Replace it? Its files, also ones you changed, are removed only after the new bundle is complete.` |

## Project Structure

```text
src/export/bundle_recovery.h  src/export/bundle_recovery.cpp  src/export/package.cpp
include/midigenesis/export/package.h
src/cli/studio/studio_album_export.cpp  src/gui/mainwindow.cpp
include/midigenesis/shell/recovery.h  src/shell/recovery.cpp
tests/export/bundle_safety/  tests/cli/output_never_input.cmake
tests/cli/studio/album_export/studio_album_export_check.cpp  tests/gui/test_recovery_messages.cpp
docs/cli/README.md
```

## Complexity Tracking

None.
