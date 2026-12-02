# Quickstart: your first song in the studio

MG-573. Four short parts: make a song, edit a few notes, review a proposal, export MIDI files. Everything here works
offline: the studio composes with its own engine and never contacts an AI provider unless you set one up yourself
(see the AI composer guide, MG-575). The studio opens in Studio 2.0, the default layout since MG-406; the classic
layout (`--shell=classic`) is not covered here.

Every step names commands as they appear in the current studio. CTest `docs.round3_guide_mg573` checks every menu
name and key below against the studio's command map ([keyboard map](../round3/ux/keyboard.md)), every cited test
against the registered tests, and every picture: only real captures of the studio are used, and a screen without a
capture is marked as pending.

Start `midigenesis_studio.exe` (installed copy, or the build-tree copy with Qt on `PATH`, see the
[build guide](build.md)). **Help > Keyboard reference** (<kbd>F1</kbd>) lists every key, and
**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds any command by name.

## Part 1: make a song

![Studio 2.0 Compose page (Simple level, dark theme)](../../.autonomy/evidence/MG-302/native-20261201T215711Z/studio2-window-compose-simple-dark.png)

*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

The studio opens on the Create page (the page tab Create, <kbd>Ctrl+1</kbd>; mirror: **View > Workspaces > Create**)
with "Compose with AI" first and the offline page "Create a song" beside it (MG-596; the capture above predates the
Compose with AI card). The steps below use the offline page.

1. Type what you want in "Describe your song", in your own words, for example `calm piano in C, about two minutes`.
   On a first run the cursor is already in this field.
2. Optionally set Style, Tempo, Length or Key. Each starts at "From the description".
3. Press **Create song** (or <kbd>Ctrl+Enter</kbd> in the description). The page shows the real job state; there is
   no invented percentage. **Cancel** stops it. Only one song is created at a time, and the button stays disabled
   while the description is empty.
4. Press **Listen** to hear it. If playback cannot start (no audio output), the page says so and offers
   **Open in Edit** instead.
5. Save: press **Save song** or use **File > Save** (<kbd>Ctrl+S</kbd>). In a song workspace every finished change
   is already saved as a version, and the page says "Every change is saved as a version in the song workspace";
   otherwise it says the song is not saved to a file yet and points to **File > Save**. How versions are stored is explained in the
   [workspace format guide](workspace-format.md).

If saving fails, the page and the project header say so and keep your work; fix the cause (for example free some
disk space) and use **Edit > Retry save**. If another window already edits the song, this one opens read-only and
says that nothing here is saved.

Tested by `test_simple_mode`, `core.shell_simple`, `test_first_run_accessibility` and `ux.studio2_first_song`.

## Part 2: edit a few notes

![Studio 2.0 Edit page with the layered piano roll (Simple level, dark theme)](../../.autonomy/evidence/MG-302/native-20261201T215711Z/studio2-window-edit-simple-dark.png)

*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

1. Press **Open in Edit**, or switch with **View > Workspaces > Edit** (<kbd>Ctrl+2</kbd>). The piano roll shows the
   notes of every visible track; the active track is drawn in front and only its notes can be edited.
2. Pick the track to edit in the Tracks panel (arrow keys, then <kbd>Enter</kbd>), or press <kbd>Alt+Down</kbd> and
   <kbd>Alt+Up</kbd> in the roll.
3. Add a note: press <kbd>B</kbd> for the draw tool and click (drag to set the length), or press
   <kbd>Ctrl+Enter</kbd> to add one after the note cursor.
4. Change notes: drag a note to move it or its edge to resize it. With the keyboard, select with
   <kbd>Ctrl+Right</kbd> and <kbd>Ctrl+Left</kbd>, then move pitch with <kbd>Up</kbd> and <kbd>Down</kbd> (add
   <kbd>Shift</kbd> for an octave), time with <kbd>Right</kbd> and <kbd>Left</kbd>, and remove with
   <kbd>Delete</kbd>.
5. Each gesture is one change. Undo it with **Edit > Undo** (<kbd>Ctrl+Z</kbd>) and bring it back with
   **Edit > Redo** (<kbd>Ctrl+Y</kbd>). Locked notes and tracks are never changed.
6. Listen with **Transport > Play/Pause** (<kbd>Space</kbd>); **Transport > Stop** stops.

Tested by `test_layered_roll_create`, `test_layered_roll_move`, `test_layered_roll_selection` and
`test_document_workspace`.

## Part 3: review a proposal

![AI composer panel, Workbench tab](../../.autonomy/evidence/MG-302/native-20261201T215711Z/studio2-dock-dockComposer-tab-workbench.png)

*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

The composer workbench suggests changes with the offline engine; nothing changes in your song until you approve.

1. Open **View > Composer workbench**. In Studio 2.0 this opens the AI composer panel on its Workbench tab.
2. On the Proposals tab press **Generate proposals**. The list shows each proposed change with its role and title.
3. Select one and press **Compare** to see the current song and the candidate side by side. **Audition current**
   and **Audition candidate** play each version.
4. Press **Approve** to apply exactly the compared candidate as one change (undo removes it again), or simply leave
   it: proposals you do not approve change nothing.

Tested by `test_composer_workbench` and `test_workbench_workspace`.

## Part 4: export MIDI files

![Guided export dialog](../../.autonomy/evidence/MG-302/native-20261201T215711Z/studio2-dialog-ExportAssistantDialog.png)

*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

1. Choose **File > Guided export...**.
2. Tick what you want: "Full song MIDI", "One MIDI file per track", "Stem metadata and DAW import checklist" and, if
   you like, "Audio previews (song and each track, WAV)".
3. Choose the Folder and Name. The list "Files to be written" shows every file before anything is written.
4. Press **Export**. Existing files are only replaced when you tick "Replace files"; Cancel writes nothing, and the
   song itself is never changed by an export.

**File > Export production MIDI...** writes the same MIDI files directly, and **File > Export bundle...** writes the
full production bundle described in the [tutorial](tutorial.md#3-export-a-production-bundle-and-reproduce-it).
Tested by `test_export_assistant` and `core.export_assistant_standalone`.

## Next steps

- [Professional guide](professional.md): the piano roll in depth, arrangement, versions, alternatives and shortcuts.
- [Workspace format guide](workspace-format.md): how songs are stored, backups and restore.
- [Troubleshooting](troubleshooting.md).
