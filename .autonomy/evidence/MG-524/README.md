# MG-524 Export assistant: evidence

This was a worktree agent run on 2026-11-30, on top of MG-523 (ca2bd7e). In the interface the feature is called **Guided export** (File > Guided export..., Alt+F, G). The UX glossary (MG-308) reserves "assistant" for AI roles, and `ux.glossary` enforces that. Code and spec names still use "assistant".

## Logs

- `red-phase-build.log`: before the implementation, the new tests failed to compile with C1083 (`midigenesis/export/export_assistant.h` missing).
- `ctest-release-targeted.log`: the targeted Release suite, 91/91 passed. It covers:
  - the export assistant, the production export and the MIDI suites;
  - the studio, the keyboard map, naming and focus;
  - all `ux.*`, `governance.*`, `docs.*`, research and script checks.
- `test_export_assistant-output.txt`: the QtTest output (5/5 functions including init and cleanup).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 263/263, including `core.export_assistant_standalone`. After convergence tasks T012 and T013 (an audio failure keeps the MIDI files and reports the error; a destination folder holding none of the planned files needs no confirmation) were added to the check, it was rebuilt and rerun in both Release and core-debug, and passed.

## Problems found and fixed during the run

- On the first UX check, `ux.glossary` reported 12 defects, all for the avoided word "assistant" in capability-map labels. The user-facing name changed to "Guided export", and the object names were kept.
- `ux.capability_map` reported the dialog's `box()` naming helper as an unrecognized naming site. The helper was registered in `scripts/ux_gui_inventory.py` (HELPERS and KNOWN_DYNAMIC), as earlier panels do, so the four check boxes are extracted.

## What the tests show

**Plan.** Planning writes nothing.
- For a song with a non-empty, an empty and a muted track, the plan lists the song file, one stem per non-empty track (muted tracks included, matching the production defaults) and the two metadata files.
- Selecting audio adds a song WAV and one WAV per stem.
- Refusals: `export.nothing`, `production.no_parent` and `production.empty`.

**Reuse.**
- Every MIDI and metadata file is byte-identical to `exportProductionMidi`, and to File > Export production MIDI in the studio, for the same song and name.
- The set of files written equals the plan.
- The staging folder is removed after success, after a cancel and after a replace.

**Explicit overwrite.**
- With no existing files there is no confirmation.
- When files exist, the confirmation receives exactly the planned files that exist (6).
- Declining writes nothing, so the song file stays byte-identical, and the status says "nothing was written".
- Confirming replaces exactly those 6 files. An unrelated `readme.txt` (`my notes.txt` in the core check) is untouched, and previews not selected in this run stay as they were.
- The default confirmation dialog is titled "Replace existing files?", offers "Replace files" and Cancel, and makes Cancel the default. It lists the files in its details.

**Audio previews.** They are valid 16-bit stereo WAV files (`RIFF`, parsed by `audio::parseWav`), rendered with the selected instrument source. In tests that source is the oscillator default.

**Song.** Exporting never changed the song.

**Dialog.** It has no naming defects, the commit button is labelled "Export", and the status line never takes focus.

## Limitations

- Nobody listened to the previews and no DAW import was performed; both are optional owner validation.
- Articulation maps and controller lanes stay at the production defaults. Those options remain available in the CLI and the production export.
