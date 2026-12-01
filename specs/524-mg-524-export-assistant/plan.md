# Implementation Plan: MG-524 Export assistant

**Branch**: worktree branch (spec dir `524-mg-524-export-assistant`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The work splits into two layers.

**Core (Qt-free): `exporter::planAssistantExport` and `exporter::runAssistantExport`** in `include/midigenesis/export/export_assistant.h`.

- **Planning** computes the destination and every file name. It writes nothing. The names come from the same public pieces the MG-295 export uses: `safeFileName`, `buildProductionSmf` (the stem exclusions), and the track's display name. Each planned file is marked if it already exists.
- **Running** does the following, in order:
  1. Asks for confirmation when any planned file exists. Declining writes nothing.
  2. Calls the unchanged MG-295 `exportProductionMidi` into a hidden staging parent.
  3. Checks that the production result lists exactly the planned MIDI and metadata files.
  4. Copies the selected files into `<folder>/<name>/`, writing each atomically.
  5. Renders the audio previews with the given backend, either the song or one soloed track per preview.
  6. Always removes the staging folder.

  Files in the destination that are not in the plan are never touched.

**Studio: `ExportAssistantDialog`** (`exportAssistantDialog`).

- Controls:
  - four check boxes: `exportSongMidi`, `exportTrackMidi`, `exportStemMetadata`, `exportAudioPreviews`;
  - folder: `exportFolder`, with a `exportBrowse` button;
  - `exportName`;
  - a plan list, `exportPlan`;
  - the commit button, `exportRun`, labelled "Export".
- Replacing existing files needs confirmation in a `QMessageBox` titled "Replace existing files?". It names the files, offers "Replace files" and Cancel, and Cancel is the default (S606).
- For tests, the confirmation is replaceable through a confirm hook.
- The menu entry is File > &Guided export... (`actionExportAssistant`).

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6 Widgets for the dialog.

**Testing**:

- `tests/core_standalone/export_assistant_check.cpp` (`core.export_assistant_standalone`, every preset) checks:
  - The plan lists the song file, one stem per non-empty track, and the two metadata files.
  - Audio adds a song WAV and one WAV per non-empty track.
  - Planning writes nothing.
  - **Byte identity with `exportProductionMidi`** for the same song and name, compared file by file.
  - Overwrite declined: nothing changes and no new files appear. Overwrite confirmed: only the planned files are replaced, and an unrelated file survives.
  - Refusals: empty song, missing folder, nothing selected.
  - The staging folder is removed after success, after a decline, and after a failure.
  - The WAV files parse as 16-bit stereo audio with a duration greater than 0.
- `tests/gui/test_export_assistant.cpp` (RUN_SERIAL, starts the studio) checks:
  - The dialog's default choices and plan text.
  - The confirm hook is called with the existing files only.
  - Cancel writes nothing.
  - The song is unchanged.
  - Naming defects and the menu action.
  - The selected instrument source is used for audio. In the test this is the oscillator default, since FluidSynth is not loaded.

## Constitution Check

- II: the planner and runner are core, deterministic code with no Qt.
- IV: the MIDI output comes from MG-295 unchanged.
- V: test-first.
- VI: no listening claims are made.
- VII: nothing outside the plan is written.

Result: pass.

## Project Structure

```text
include/midigenesis/export/export_assistant.h, src/export/export_assistant.cpp       (new, core)
src/gui/export_assistant_dialog.{h,cpp}                                               (new)
src/gui/mainwindow.{h,cpp}                                                            (File > Export assistant..., accessor)
tests/core_standalone/export_assistant_check.cpp; tests/gui/test_export_assistant.cpp; tests/CMakeLists.txt
docs/round3/ux/keyboard.md, capability-map.md, inventory; docs/round3/research/mg-524-export-assistant.md (S606, S607)
```
