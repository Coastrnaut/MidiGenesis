# Implementation Plan: A person can fit marked words to a melody that is already in the song (MG-4123)

**Branch**: `fix/lyric-fit` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MG-1476 setter (`gen::setLyricOnMelody`, src/generators/lyric_prosody.cpp:235) is reached from nowhere. This id adds
one Qt-free fit step that runs the setter on one part's notes and keeps the result in the song's stored settings
(`lyric.track.<part id>`), a studio command `studio lyric fit` that stores it as the person's version, a window in the
studio's Edit menu that does the same, and one lyric meta event (FF 05) per set syllable in the MIDI export. No note
changes anywhere on this route; `--lyrics` on generate (MG-1613) is not touched.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 Widgets for the window only
**Primary Dependencies**: mg_core (generators, midi, core Json), mg_studio_cli, mg_gui
**Storage**: `Composition::metadata` (saved with every version, src/core/score.cpp:207 and :419)
**Testing**: one Qt-free core check (`mg_core_tests`), one in-process studio check (Registry, MemoryWorkspaceStore), one
offscreen Qt window test
**Target Platform**: Windows x64 (record), Linux and macOS development
**Project Type**: desktop app with CLI and core library
**Performance Goals**: the setter is O(syllables x onsets) with at most 512 x 4,096; nothing more is needed
**Constraints**: mg_core stays Qt-free; MGL grammar and schema unchanged; a song without the entry exports the same bytes
**Scale/Scope**: one part per fit; one entry per part

## Constitution Check

- I Native toolchains: C++/CMake only; no script. Pass.
- II Offline, deterministic core: no provider, no network; the fit is deterministic (the setter's earliest-start tie rule).
  Pass.
- III Modular engines: the fit lives in generators, the event writer in midi, the command in studio, the window in gui.
  Pass.
- IV Verified MIDI: lyric events are standard FF 05 metas on the part's track, ordered before the note-on at the same
  tick by the writer's rank (metas rank 1, src/midi/smf.cpp:298-302); test reads them back. Pass.
- V Proportionate verification: each AC has a test with its planted fault (quickstart). Pass.
- VI Honest quality: the share is a count, not a judgement; no listening claim. Pass.
- VII Provenance and privacy: words are the person's own text, stored in the song, not sent anywhere. Pass.
- Studio 2.0: one version through the workspace service (stale base refused); locks protect notes and the fit changes
  none. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4123-mg-4123-words-fitted-to-existing-melody/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lyric-fit.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/lyric_marks.h      new: entry key, encode/decode of the stored entry, lyric events of a track
src/midi/lyric_marks.cpp                    new
src/midi/smf.cpp                            compositionToSmf: lyric events of each track after its name (one call)
include/midigenesis/generators/lyric_fit.h  new: fitLyricToTrack (parse, set, store, report lines)
src/generators/lyric_fit.cpp                new
src/cli/studio/studio_lyric.cpp             new: `studio lyric fit`
src/cli/studio/studio_core.h                declare addLyricCommands
src/cli/studio/studio_commands.cpp          register it
src/gui/lyric_fit_dialog.h/.cpp             new: the window
src/gui/mainwindow.cpp                      Edit menu entry "Fit words to melody..."
tests/core_standalone/mg4123_lyric_fit_check.cpp   new (4/4, 3/4, 6/8; notes unchanged; export events; bytes)
tests/cli/studio/lyric/mg4123_lyric_fit_cli_check.cpp  new (command on a memory workspace)
tests/gui/test_mg4123_lyric_fit_dialog.cpp  new (offscreen)
tests/core/CMakeLists.txt, tests/gui/CMakeLists.txt   registration
```

**Structure Decision**: the stored entry's format lives in midi (the writer reads it and generators already link with
it inside mg_core), so the exporter does not depend on generators.

## Amendment 2026-12-23: US5 (FR-007, FR-008), branch `fix/small-ends-before-gate`

No new module, command, window or stored value. The compile guard that already asks before a compile replaces other music
(MG-464) gets the words as one more loss; the ways without a question add one sentence to the message they already give.
The left-out syllables become one more kind of line in the export report that already names changed values (MG-4193).

```text
include/midigenesis/midi/lyric_marks.h, src/midi/lyric_marks.cpp   fittedWordsText, droppedWordsText; the left-out list
include/midigenesis/midi/smf.h, src/midi/smf.cpp                   SmfLyricGap, SmfExportReport::lyricLines
src/export/package.cpp, src/export/production_midi.cpp             the lines, the item kind lyric_left_out, part numbers
include/midigenesis/workspace/mgl_compile_guard.h, src/workspace/mgl_compile_guard.cpp   the words as a loss
src/gui/mgl_editor.cpp, src/gui/composer_workbench.cpp             the question and the sentence after; plain-text labels
src/cli/studio/studio_plan.cpp, studio_album_export.cpp            `plan apply`; the notes of an export folder
docs/cli/README.md, docs/guides/professional.md                    both behaviours
```

Constitution, again: II offline and deterministic: the texts come from the song only. IV verified MIDI: the bytes of a
file are the same with and without the report (tested). VII privacy: the words are shown to the person who typed them on
their own screen and in their own command output; nothing is sent and no log is written. Studio 2.0: nothing is written
before the confirmation. The MG-464 rule table is unchanged for a song without words. Pass.

## Complexity Tracking

None.
