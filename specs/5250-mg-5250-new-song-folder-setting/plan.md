# Implementation Plan: A setting says where new songs are saved

**Branch**: `feat/mg-5250-new-song-folder-setting` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5250-mg-5250-new-song-folder-setting/spec.md`

## Summary

One small file in the window code answers "where do new songs go". The page New song, New song with AI and the opening of a batch song ask it each time. A small page in Settings > Advanced changes it. The warning for synced folders is today's; a suggestion in the person's user folder comes with it.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: Qt 6 Widgets, as today; nothing new
**Storage**: one value in the program's settings of this user, `songs/newSongFolder`; no value means the default
**Testing**: CTest, Qt tests offscreen in `mg_studio_tests`, each with its own settings file and folders
**Target Platform**: Windows x64; the same code on Linux and macOS
**Project Type**: desktop program
**Performance Goals**: none; a folder is looked at only when a page is shown or a song is saved
**Constraints**: no folder is made before a song; no song is touched; the path is never sent
**Scale/Scope**: one new source file, about 5 changed ones, one new test file

## Constitution Check

- Offline and consent: pass. No connection; the folder's path isn't part of any request.
- Qt-free core: pass. The rule for synced folders stays in `mg_core` (`locationRisk`); the new code is in the window library.
- Durable songs: pass. Saving uses the same path as today (`writeSongFolder`, `attachWorkspace`); a failed save keeps the paid answer.
- No silent change: pass. The default stays; a suggestion needs a press.
- Verification: tests red first; planted faults as patches, one for each way that ignores the setting (AC-3).

After the design: unchanged, no violation to justify.

## The change

1. **`src/gui/new_song_folder.h/.cpp`** (new):
   - `newSongFolder(settings)`: the folder in use, whether the person set it, and a stored value that can't be used.
   - `defaultNewSongFolder()`: Documents\MidiGenesis, empty when there is no Documents folder.
   - `folderWarning(folder)` and `suggestedSongFolder(folder, home)`: by `composer::checkLocation` and `locationRisk`, the rules of today. `home` comes from `qt::studioHomeFolder()` (studio_profile): the person's user folder, empty with a profile of its own, and an empty one suggests nothing (FR-013).
   - `whyFolderUnusable(folder)`: empty when a song folder can be made there. It looks only, it makes nothing.
   - `setNewSongFolder(settings, folder)`: refuses with the reason (FR-005); an empty folder goes back to the default.
   - `NewSongFolderPage`: the page in Settings, with the folder, the warning, and the buttons.
2. **Settings**: one entry `advanced.newSongs` in `settings_catalog.cpp`, its page in `settings_window.cpp`. After a change the page's factory tells an open window New song with AI to show its folder again.
3. **`StudioShell::newSongFolder()`** reads the setting. Its own second value goes; `setNewSongFolder()`, which only tests use, writes the setting.
4. **New song with AI** (`ai_new_song_window`): gets a function in the place of a fixed folder and asks it when it saves. One line under the status names the folder, the warning or the reason why it can't be used.
5. **Page New song** (`quick_start_wizard`): fills in the setting's folder; keeps in the draft which folder was only filled in; a button for the suggested folder beside the warning.
6. **Guides**: quickstart.md (two places) and professional.md say where the setting is.

## Texts a person sees (for the owner)

1. Settings entry: "Folder for new songs". Below: "Where new songs are saved, by New song and by New song with AI. Songs made before stay where they are."
2. Buttons: "Choose another folder...", "Use the default folder", "Use <suggested folder>".
3. Window New song with AI: "The song will be saved in a new folder in <folder>."
4. There with a synced folder: "Warning: <today's warning> You can change it in Settings > Advanced > Folder for new songs."
5. There when the folder can't be used: "The song can't be saved in <folder> at the moment: <reason>. Choose another one in Settings > Advanced > Folder for new songs."
6. Reasons: "it can't be found, and no folder above it either", "it is a file, not a folder", "it is in the folder of a song", "it isn't a full path", or today's sentence of the page New song.
7. Settings, a refused choice: "<folder> isn't used for new songs: <reason>. The folder stays <folder in use>."
8. Settings, a damaged value: "The stored folder \"<value>\" isn't a full path, so the default folder is used."
   Settings, a stored folder that can't be used now: "New songs can't be saved there at the moment: <reason>."
9. No Documents folder: "No Documents folder was found. Choose a folder for new songs.", in the window New song with AI: "No Documents folder was found. Choose a folder for new songs in Settings > Advanced > Folder for new songs."
10. New song with AI, the song couldn't be saved because of the folder: "The song is still here: when the folder can be used, press Save the song. Nothing is sent again.", with the button "Save the song".
11. Settings that can't be written, in text 7 as the reason: "the settings could not be written".

The warning itself is today's: "'OneDrive' is a synchronised folder: syncing a live song database can damage it; prefer a local folder and archive export."

## Project Structure

### Documentation (this feature)

```text
specs/5250-mg-5250-new-song-folder-setting/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/new_song_folder.{h,cpp}         new
include/midigenesis/qt/studio_profile.h, src/qt/studio_profile.cpp   studioHomeFolder()
src/gui/settings_window.cpp             the page's factory
src/gui/ai_new_song_window.{h,cpp}      the folder is asked, and named
src/gui/quick_start_wizard.{h,cpp}      the folder that is filled in, the suggestion
src/gui/studio_shell.{h,cpp}            newSongFolder()
src/shell/settings_catalog.cpp          the entry
tests/gui/test_new_song_folder.cpp      new
tests/qt/CMakeLists.txt                 named tests
docs/guides/                            where the setting is
```

**Structure Decision**: the window library, because only windows make songs in a folder of the program's choice.

## Tests

One Qt test, `test_new_song_folder`, with a named CTest for each acceptance criterion:

- `backlog.mg5250.ac01_all_three_ways`: page New song, New song with AI (mock reply) and a batch song land in the set folder; the old folder's files keep their bytes, no request holds the path, and the setting is still there after a new start.
- `backlog.mg5250.ac02_default_stays`: without a value, `newSongFolder` and the page's location are Documents\MidiGenesis. No song is made there, because it is the person's real folder.
- `backlog.mg5250.synced_is_named`: the three places warn and suggest; not synced: nothing; a synced user folder: no suggestion.
- `backlog.mg5250.own_profile_names_nothing`: a profile of its own in a synced folder: both pages show the profile's folder and suggest nothing; without the profile, before and after, they suggest the user folder. `build.studio_own_profile` finds a line of the window code that asks the computer for the user folder itself.
- `backlog.mg5250.unusable_folder`: refused in the settings; named before the send; the arrived song is saved after a change with no second request.
- `backlog.mg5250.ac03_change_elsewhere_seen`: the settings file is written over as by another program; the line is right when the window is active again.
- `backlog.mg5250.ac03_other_reason_no_save`: a song folder was opened meanwhile; no advice, no button, the answer is kept.
- `backlog.mg5250.kept_draft_follows`: filled in follows, chosen stays, an old draft with the default follows.

Older tests with the setter keep their meaning, now through the stored value.

Planted faults, only as patches and on the lead's order: the page New song, New song with AI, and the batch each take the default folder (3 patches, each red in `ac01`).
