# Troubleshooting

## CLI errors

Every command-line failure prints `error: <message>` on stderr and exits with a non-zero code. The codes and what to
do about each are listed in [Exit codes](../cli/README.md#exit-codes).

## Qt not found at configure

The message is `Qt 6 (MSVC x64) not found...`. Install Qt 6.5 or newer for **MSVC x64**, including the
*Qt Multimedia* add-on. Then do one of the following:

- Install it under `C:\Qt\6.x.y\msvc2022_64` (auto-discovered), or
- set `$env:QTDIR = "C:\Qt\6.11.1\msvc2022_64"` before `cmake --preset windows-msvc`, or
- create a `CMakeUserPresets.json` that inherits `windows-msvc` and sets
  `"CMAKE_PREFIX_PATH": "C:/Qt/6.11.1/msvc2022_64"`. Do not commit personal paths.

`Refusing Qt kit: ...` means the kit is MinGW, 32-bit or an incompatible MSVC build. Use an `msvc20xx_64` kit.
If you only need the core and the CLI, use the `windows-msvc-core` preset, which needs no Qt.

Delete `build\windows-msvc` and configure again after changing Qt kits. CMake caches the old path.

## Studio does not start: missing DLLs or platform plugin

- **`Qt6Core.dll was not found`** when you start the studio from the build tree: the build tree has no Qt
  DLLs. Prepend `C:\Qt\<ver>\msvc2022_64\bin` to `PATH`, or run the installed copy
  (`cmake --install ...`, see the [build guide](build.md#5-install-and-package)).
- **`no Qt platform plugin could be initialized`** / **`Could not find the Qt platform plugin "windows"`**:
  - Installed copy: `plugins\platforms\qwindows.dll` must exist next to `bin\`, and `bin\qt.conf` must be
    present. Reinstall, or run `cmake -DMG_PKG_PREFIX=<prefix> -P cmake/check_package.cmake`, which reports missing files.
  - Build tree: set `$env:QT_PLUGIN_PATH = "C:\Qt\<ver>\msvc2022_64\plugins"`.
  - Do not set `QT_QPA_PLATFORM=offscreen` globally. The tests use it, and it hides the window.
- **`MSVCP140.dll` / `VCRUNTIME140.dll` missing** on another machine: use the install or ZIP, which ships
  the VC++ runtime. A run on a clean machine has not been verified yet.

## No sound from preview

The preview renders with the built-in oscillator synth and plays on the default output device. The
status bar says `Nothing to preview: no unmuted track has notes` when every track with notes is muted, or
when solo excludes them. Check the default device in Windows sound settings. Audibility on local speakers
has not been confirmed by a person yet. As an alternative,
`midigenesis render song.mgproj --out song.wav` writes a WAV you can play in any player.

## After a crash

Start the studio again and open the song as usual. Do not delete any file first: the studio offers to recover.

**Song workspaces** (a song folder, the default). When the last session of a song did not close
normally, the studio checks it before anything is written and asks **Recover song** with three choices:

- **Recover** (the default) keeps every stored version and draft. Requests that may have been sent are marked
  uncertain and tasks that were running are marked interrupted; nothing is resent, no task is resumed and nothing is
  deleted. An uncertain request is retried only by you, after you confirm the possible duplicate charge.
- **Open read-only** shows the song without changing it.
- **Export...** saves a copy of the song as a new `.mgproj` file that you choose, then shows the song without changing it.
  An existing file is never overwritten; when nothing could be written, the window says why.

A song opens on the branch that this window last showed. **Edit > Switch branch...** goes back to main.

If edits could not be saved before the crash, the studio then offers them: put them back, save them as a file, keep them for later
or discard them ([Recovery](professional.md#recovery)). Do not delete the folder `kept-edits` of the song before that; it is the
only copy of those edits.

In the studio, see [Recovery](professional.md#recovery) in the professional guide. The storage details are in
[After a crash](../architecture/README.md#after-a-crash) of the workspace format reference.

**Classic projects** (`.mgproj` without a song folder) use the recovery journal:

- Location: `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio\recovery.mgj`.
- Each studio window writes a journal of its own. A second window uses `recovery-2.mgj`, the next one `recovery-3.mgj`, and so
  on up to 99. No window offers, writes or deletes the journal of a window that is still open.
- While the document has unsaved changes, the studio saves a snapshot every 60 s, unless the song is the same as in the last
  one. Each record carries a SHA-256 hash, and a torn or corrupt tail is ignored. On a normal close, the journal is cleared.
- Above 64 MiB the journal is cut down to the last two snapshots.
- If the studio finds a journal that gives no song, the status bar names the file and the reason. The file is moved aside, unchanged,
  as `recovery.unreadable-<date and time>.mgj` beside it, and the studio goes on with a new journal, so a later crash is still offered.
  Delete the moved file if you don't need it. If another program has the journal open, it stays where it is and the next start tries it
  again.
- When the studio starts and finds a journal, it asks *A recovery journal was found. Restore the last autosaved
  state?* **Yes** (the default) restores the newest valid snapshot and the status bar says so. **No** (also
  Escape or closing the prompt) keeps the journal exactly as it is and offers it again at the next
  start. **Discard** asks once more and deletes the journal only when you confirm. Save often with `Ctrl+S`.
  If there are several journals (`recovery-<number>.mgj` beside the usual one), the studio offers the one written last. The others
  stay, the status bar names them, and a later start offers them.
- Do not delete `recovery.mgj` before you have started the studio once after a crash; it is the only copy of the
  unsaved changes. To discard it, choose **Discard** at the prompt and confirm.
- When you open another project or song folder and answer **Discard** to *The song has unsaved changes*, the journal of
  the discarded song is deleted once the other song is open. After **Cancel** it stays.

**A plan that Claude had already sent** is not lost when the studio stops, when you cancel late or when the song could not be
made. **Generate > Kept AI plans...** lists it. **Make the song from this plan** sends nothing.

**Compose puts its song only in the place of the song it was made for.** When you opened another song, switched the branch or
changed the song meanwhile, or a lock is in the way, the open song stays as it is. **Generate > Use the composed song** puts the
composed one in place. It is kept until you compose again or close the studio. While a recording runs or waits for your decision, a
composed song is kept in the same way and a second one isn't composed; the notice says where the first one is.

## "Another program has it open"

OneDrive, a virus scanner or a backup program opens a new file for a moment. On Windows that stops every other program from replacing the file.
MidiGenesis therefore tries again: for up to 2.5 seconds in a batch and for a quarter of a second in a window. If the file is still
held, the message names it. The old file stays as it was. Close the other program, or wait until it is done, and save again.

A song batch waits longer. When it can't check or renew its `runner.lock`, no new song starts, and the songs under way go on. After 120
seconds the batch stops and says why. The songs so far are saved; start the run again when the file is free. If the message says that the
file is damaged and can't be read, no other program holds it: check that no other batch runs in this folder, delete `runner.lock`,
then start the run again.

A folder that isn't synced avoids these holds.

## An older version of MidiGenesis doesn't open my song any more

The song was upgraded by a newer version. The studio asks **Upgrade this song?** before it does that; a command that writes to the song or
makes a backup or an archive of it upgrades without a question and says so in one line. An upgraded song can't be changed back.
Before the upgrade, a copy of the song file is kept in the song's folder, in `migration-backups`, in a folder of its own. That folder's
name begins with both version numbers, for example `pre-v11-to-v12-`, and it holds two files. MidiGenesis never deletes it.

To go on in the older version, make a new song from that copy **with the older version**. The new folder must lie outside the song's
folder. Leave the copy's folder as it is, with both of its files.

This needs an older version from 22 December 2026 or later. An earlier one says `unknown backup manifest schema` and makes nothing; keep
the copy and the upgraded song as they are.

- In its studio: **File > Restore Backup as New Workspace...**, then the folder of the copy and a new folder for the song. If it shows a
  list first, choose *A backup folder that I choose*.
- Or with its command line, where `COPY` is the folder of the copy and `NEWDIR` is a folder that doesn't exist yet:

  ```powershell
  midigenesis_ws restore COPY --into NEWDIR
  ```

Don't use the newer version for this: the song that it makes from the copy is upgraded too.

What the copy doesn't hold: everything that you changed after the upgrade, and the other files of the song's folder, such as its `backups`
and `kept-edits`. The upgraded song keeps all of that and stays as it is, so you can still open it in the newer version.
The library may list both songs, because they have the same identity; step 7 of the
[restore procedure](../architecture/README.md#restore-procedure) says how to choose one.

## Library database

- Location: `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio\library.sqlite` (SQLite through Qt Sql). It is
  created or migrated when the studio starts. Jobs still marked `running` from a crashed session are
  marked `interrupted`.
- If the database cannot be opened (locked by another process, read-only folder, corrupt file), the
  *Library* tab is not shown. Close other studio instances. If the file is corrupt, rename it and restart
  the studio, which creates an empty one. The library is only an index: your `.mgproj` and bundle files
  are not stored in it.
- The studio adds a project to the library when you save or export it; projects never saved or exported
  are not listed. Deleting an entry asks for confirmation and removes only the index row.

## Provider call log

- Location: `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio\provider-calls.jsonl`, one line per AI request.
- Three routes keep a file of the same name of their own: Claude Code in its data folder (`claude-cli`), a song batch in its run
  folder, and the command-line critic (`studio critique`) in the settings folder, next to `consent-store.json`.
- Each line holds the model, the sampling settings that were sent and what is known about the server that ran the
  model. It holds no prompt, answer, key or file path, and no server address: only the kind of provider is named.
- The file can be moved, renamed or copied while the studio is closed. The studio starts a new file on the next request.
- The line is written before the request is sent. If it cannot be written (full disk, read-only folder), the request
  is not sent and the message names `identity.write_failed`. Free some space or fix the folder and try again.
  A song batch then stops (`factory.call_log_unwritable`); the songs it had not started stay unstarted.
- A damaged line does no harm: the other lines stay readable and new ones are added after it.

## Layout and settings

*View > Save layout* (classic studio) stores dock positions in the per-user Qt settings
(`HKEY_CURRENT_USER\Software\MidiGenesis\MidiGenesis Studio`, in the key `window` inside it). If the docks become
unusable, close the studio and delete only that key `window`. Keep the rest: the key above it also holds your
provider choice, spending limits and prices, shortcuts and recent songs. In the default studio, *View > Reset layout*
forgets the saved layout of the current workspace and level.

## Piano roll draws without the graphics card

The piano roll draws in software by default. If you turned on accelerated drawing (`MIDIGENESIS_ROLL_RENDER=auto` or
`on`), the studio may switch back to software while you work, for example when the graphics context is lost, a remote
desktop session starts, no OpenGL context can be created, the OpenGL version is too old or only a software OpenGL
renderer exists. It then says once: `Piano roll drawing switched to software rendering: <reason>. Editing is
unchanged.` Nothing is lost: a drag that was in progress finishes as the same edit, and the selection and view stay
as they were. Keep working; drawing may be slower on large songs. To stay on software drawing, set
`MIDIGENESIS_ROLL_RENDER=off` or leave it unset. Tested by `test_render_fallback` and `core.pianoroll_render_fallback`.

## A studio script run was stopped

`midigenesis_ws studio run` runs a script of steps on a song. If the run is stopped in the middle (the terminal is
closed, the process is killed or the machine loses power), what is left depends on how it ran:

- With `--atomic` (recommended) the steps run on a draft branch and the song gets one version only when every step
  has succeeded. A stopped run leaves the song exactly as before it started, or with every change, never half.
- Without `--atomic` each step that finished is already a version of the song; the steps after the stop did not run.

In both cases the song folder opens cleanly and every earlier version is still there. Check with
`midigenesis_ws history <song>`, then run the script again (with `--atomic` there is nothing to undo first).
Tested by `cli.r6_studio_script_kill_census`.

## Build and test problems

- Fewer `governance.*` tests than expected, only when you build MidiGenesis from source: CMake did not find Python 3.10
  or newer when it configured, so the developer checks that need Python were not registered. The other checks run
  without it, but `oracle.theory_parity` is always registered and fails without Python.
  The studio itself needs no Python. If you want these checks, install Python and configure again.
- A generator mismatch error (`Visual Studio 18 2026` not found): use the `windows-msvc-vs2022` preset on
  Visual Studio 2022.

## Reference: Troubleshooting

### CLI exit codes

Every failure prints `error: <message>` on stderr. The codes are defined in
[src/cli/main.cpp](../../src/cli/main.cpp). The examples in this table were reproduced against the 0.1.0
Release build.

| Code | Meaning | Example that triggers it | What to do |
|---|---|---|---|
| 0 | success | any successful command (`validate` may still print warnings) | - |
| 2 | usage | `midigenesis` with no arguments; `generate --preset jazz` without `--out` (`--out is required`); non-numeric `--seed` (`--seed needs a whole number, got 'abc'`) | run `midigenesis` to see the usage text |
| 3 | I/O | `analyze missing.mgproj` (`cannot read '...'`); output folder not writable | check the path and permissions; quote paths with spaces |
| 4 | parse | `validate song.wav` (`[midi.bad_header] missing MThd chunk`); `batch` on a file without `"schema": "midigenesis.batch"` | pass a Standard MIDI File or `.mgproj`; check the JSON of the batch config |
| 5 | validation | `generate --preset nope` (`unknown preset 'nope'`); `validate` found errors; `reproduce` printed `not reproduced` | run `midigenesis presets` or see [engines](engines.md#genre-presets-and-profiles) for valid presets. A failed `reproduce` means a different engine version or edited files |
| 6 | generation/export | composing or rendering failed; `export` could not write a bundle; any `batch` item failed (`batch done=N failed=M`) | read the `item '...' failed:` lines; try another `--form` or seed |

Warnings such as `warning [score.overlap] same-pitch overlap` come from `validate`. They describe the
material and do not make the command fail.

### Qt not found at configure

The message is `Qt 6 (MSVC x64) not found...`. Install Qt 6.5 or newer for **MSVC x64**, including the
*Qt Multimedia* add-on. Then do one of the following:

- Install it under `C:\Qt\6.x.y\msvc2022_64` (auto-discovered), or
- set `$env:QTDIR = "C:\Qt\6.11.1\msvc2022_64"` before `cmake --preset windows-msvc`, or
- create a `CMakeUserPresets.json` that inherits `windows-msvc` and sets
  `"CMAKE_PREFIX_PATH": "C:/Qt/6.11.1/msvc2022_64"`. Do not commit personal paths.

`Refusing Qt kit: ...` means the kit is MinGW, 32-bit or an incompatible MSVC build. Use an `msvc20xx_64` kit.
If you only need the core and the CLI, use the `windows-msvc-core` preset, which needs no Qt.

Delete `build\windows-msvc` and configure again after changing Qt kits. CMake caches the old path.

### Studio does not start: missing DLLs or platform plugin

- **`Qt6Core.dll was not found`** when you start the studio from the build tree: the build tree has no Qt
  DLLs. Prepend `C:\Qt\<ver>\msvc2022_64\bin` to `PATH`, or run the installed copy
  (`cmake --install ...`, see the [build guide](build.md#5-install-and-package)).
- **`no Qt platform plugin could be initialized`** / **`Could not find the Qt platform plugin "windows"`**:
  - Installed copy: `plugins\platforms\qwindows.dll` must exist next to `bin\`, and `bin\qt.conf` must be
    present. Reinstall, or run `cmake -DMG_PKG_PREFIX=<prefix> -P cmake/check_package.cmake`, which reports missing files.
  - Build tree: set `$env:QT_PLUGIN_PATH = "C:\Qt\<ver>\msvc2022_64\plugins"`.
  - Do not set `QT_QPA_PLATFORM=offscreen` globally. The tests use it, and it hides the window.
- **`MSVCP140.dll` / `VCRUNTIME140.dll` missing** on another machine: use the install or ZIP, which ships
  the VC++ runtime. A run on a clean VM has not been verified yet (MG-123).

### No sound from preview

The preview renders with the built-in oscillator synth and plays on the default output device. The
status bar says `Nothing to preview: no unmuted track has notes` when every track with notes is muted, or
when solo excludes them. Check the default device in Windows sound settings. Audibility on local speakers
has not been confirmed by a person yet (MG-099 real-validation pending). As an alternative,
`midigenesis render song.mgproj --out song.wav` writes a WAV you can play in any player.

### After a crash

Start the studio again and open the song as usual. Do not delete any file first: the studio offers to recover.

**Song workspaces** (a song folder, the default since Round 3). When the last session of a song did not close
normally, the studio checks it before anything is written and asks **Recover song** with three choices:

- **Recover** (the default) keeps every stored version and draft. Requests that may have been sent are marked
  uncertain and tasks that were running are marked interrupted; nothing is resent, no task is resumed and nothing is
  deleted. An uncertain request is retried only by you, after you confirm the possible duplicate charge.
- **Open read-only** shows the song without changing it.
- **Export...** saves a copy of the song as a new `.mgproj` file that you choose, then shows the song without changing it.
  An existing file is never overwritten; when nothing could be written, the window says why.

If edits could not be saved before the crash, the studio then offers them: put them back, save them as a file, keep them for later
or discard them ([Recovery](professional.md#recovery)). Do not delete the folder `kept-edits` of the song before that; it is the
only copy of those edits.

The details are in [After a crash](../architecture/README.md#after-a-crash) of the workspace format page
(tested by `test_studio_recovery` and `core.workspace_recovery_standalone`).

**Classic projects** (`.mgproj` without a song folder) use the recovery journal:

- Location: `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio\recovery.mgj`.
- Each studio window writes a journal of its own. A second window uses `recovery-2.mgj`, the next one `recovery-3.mgj`, and so
  on up to 99. No window offers, writes or deletes the journal of a window that is still open.
- While the document has unsaved changes, the studio saves a snapshot every 60 s, unless the song is the same as in the last
  one. Each record carries a SHA-256 hash, and a torn or corrupt tail is ignored. On a normal close, the journal is cleared.
- Above 64 MiB the journal is cut down to the last two snapshots.
- If the studio finds a journal that gives no song, the status bar names the file and the reason. The file is moved aside, unchanged,
  as `recovery.unreadable-<date and time>.mgj` beside it, and the studio goes on with a new journal, so a later crash is still offered.
  Delete the moved file if you don't need it. If another program has the journal open, it stays where it is and the next start tries it
  again.
- When the studio starts and finds a journal, it asks *A recovery journal was found. Restore the last autosaved
  state?* **Yes** (the default) restores the newest valid snapshot and the status bar says so. **No** (also
  Escape or closing the prompt) keeps the journal exactly as it is and offers it again at the next
  start. **Discard** asks once more and deletes the journal only when you confirm (tested by `test_studio` and
  `test_recovery_journal_kept`). Save often with `Ctrl+S`.
  If there are several journals (`recovery-<number>.mgj` beside the usual one), the studio offers the one written last. The others
  stay, the status bar names them, and a later start offers them.
- Do not delete `recovery.mgj` before you have started the studio once after a crash; it is the only copy of the
  unsaved changes. To discard it, choose **Discard** at the prompt and confirm.
- When you open another project or song folder and answer **Discard** to *The song has unsaved changes*, the journal of
  the discarded song is deleted once the other song is open. After **Cancel** it stays.

### Library database

- Location: `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio\library.sqlite` (SQLite through Qt Sql). It is
  created or migrated when the studio starts. Jobs still marked `running` from a crashed session are
  marked `interrupted`.
- If the database cannot be opened (locked by another process, read-only folder, corrupt file), the
  *Library* tab is not shown. Close other studio instances. If the file is corrupt, rename it and restart
  the studio, which creates an empty one. The library is only an index: your `.mgproj` and bundle files
  are not stored in it.
- The studio adds a project to the library when you save or export it; projects never saved or exported
  are not listed. Deleting an entry asks for confirmation and removes only the index row.

### Layout and settings

*View > Save layout* (classic studio) stores dock positions in the per-user Qt settings
(`HKEY_CURRENT_USER\Software\MidiGenesis\MidiGenesis Studio`, in the key `window` inside it). If the docks become
unusable, close the studio and delete only that key `window`. Keep the rest: the key above it also holds your
provider choice, spending limits and prices, shortcuts and recent songs. In the default studio, *View > Reset layout*
forgets the saved layout of the current workspace and level.

### Piano roll draws without the graphics card

The piano roll draws in software by default. If you turned on accelerated drawing (`MIDIGENESIS_ROLL_RENDER=auto` or
`on`), the studio may switch back to software while you work, for example when the graphics context is lost, a remote
desktop session starts, no OpenGL context can be created, the OpenGL version is too old or only a software OpenGL
renderer exists. It then says once: `Piano roll drawing switched to software rendering: <reason>. Editing is
unchanged.` Nothing is lost: a drag that was in progress finishes as the same edit, and the selection and view stay
as they were. Keep working; drawing may be slower on large songs. To stay on software drawing, set
`MIDIGENESIS_ROLL_RENDER=off` or leave it unset. Tested by `test_render_fallback` and `core.pianoroll_render_fallback`.

### A studio script run was stopped

`midigenesis_ws studio run` runs a script of steps on a song. If the run is stopped in the middle (the terminal is
closed, the process is killed or the machine loses power), what is left depends on how it ran:

- With `--atomic` (recommended) the steps run on a draft branch and the song gets one version only when every step
  has succeeded. A stopped run leaves the song exactly as before it started, or with every change, never half.
- Without `--atomic` each step that finished is already a version of the song; the steps after the stop did not run.

In both cases the song folder opens cleanly and every earlier version is still there. Check with
`midigenesis_ws history <song>`, then run the script again (with `--atomic` there is nothing to undo first).
Tested by `cli.r6_studio_script_kill_census`.

### Build and test problems

- Fewer `governance.*` tests than expected, only when you build MidiGenesis from source: CMake did not find Python 3.10
  or newer when it configured, so the developer checks that need Python were not registered. The other checks run
  without it, but `oracle.theory_parity` is always registered and fails without Python.
  The studio itself needs no Python. If you want these checks, install Python and configure again.
- A generator mismatch error (`Visual Studio 18 2026` not found): use the `windows-msvc-vs2022` preset on
  Visual Studio 2022.
- To check the ledger and the evidence table: `build/windows-msvc/Release/mg_ledger.exe validate` and
  `build/windows-msvc/Release/mg_ledger.exe evidence --check`.
