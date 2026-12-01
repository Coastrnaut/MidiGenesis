# REAPER import check, 2026-12-01 (MG-104, MG-295, MG-526)

Observed DAW result: REAPER 7.86/x64 on the reference host (Windows 11 Pro 10.0.26300, native x64). This is an
automated import by REAPER itself, driven by a ReaScript. It is not a listening test.

## Approval
On 2026-12-01 the owner, after being told about REAPER's 60-day evaluation and honour-system licence, said in chat:
"install REAPER". REAPER runs here under that evaluation licence (window title "EVALUATION LICENSE"). No licence was
bought, no account was created, no key was entered.

## Install
- Source: https://www.reaper.fm/download.php -> https://www.reaper.fm/files/7.x/reaper786_x64-install.exe
- Version: 7.86 (x64). Size: 17,254,928 bytes.
- SHA-256: 02af50cc5c5417b92efde1e8fbdb4f37564e8545c3da409782ecbe7c0e90df76
- Authenticode: Valid, signer "Cockos Incorporated" (thumbprint 05A3AE08ABCED811278217BB80E2B0B9FF70626E),
  timestamped by SSL.com.
- Installed portable, no elevation: `reaper786_x64-install.exe /S /PORTABLE /D=%LOCALAPPDATA%\Temp\mg-owner-tools\reaper\7.86\portable`
  (exit 0). There were no desktop or Start-menu shortcuts and no file associations, and nothing was written to the
  user's REAPER profile. No REAPER binaries are in the repository.
- The plugin paths in the portable reaper.ini point to an empty folder. REAPER still adds the system VST3 folders,
  and its first start ran its own out-of-process plugin scan, which is cached now.

## Method
1. Exports built by the Release CLI of this worktree (`export-commands.log`; folder paths replaced by `<exports>`):
   five presets as Type 1 SMF (`generate --out`), the MG-104 bundle (`export`, full song plus per-track files), a
   tempo/meter song, and MG-295 production exports (`midi-export`: default, `keyswitch-basic` plus
   `tests/fixtures/production/lanes_expression.json`, `cc-basic`, and a user articulation map) with stems.
   The tempo/meter song is `synthwave-295.mgproj` re-timed to 100 BPM, 90 BPM from bar 9 and 3/4 from bar 13. Its
   compose request was removed so the export uses the edited time map.
   That is the same kind of tempo change as the MG-526 gate song, written by the same SMF writer. It is not the gate
   song file itself.
2. The 41 MIDI files are in `inputs/`, listed in `inputs/manifest.json` with their SHA-256 and source path. The
   MG-295 `stems.json` metadata files sit next to them.
3. There was ONE REAPER launch: `scripts/daw/run_reaper_import.ps1` ran
   `reaper.exe -nosplash -new scripts/daw/reaper_import_check.lua` minimized, with a 300 s cap.
   - For each file, the script cleared the project and called `reaper.InsertMedia(file, 1)`, the API behind
     Insert > Media file.
   - REAPER asked its "MIDI File Import" question for every file. The watcher (Win32 messages only) ticked "Expand N
     MIDI tracks to new REAPER tracks", "Import MIDI tempo map to project tempo map at 1.1.00" and "Import N MIDI
     markers/cues as project markers", then pressed OK. Each step is in `reaper-run.log`.
   - The script wrote `reports/<file>.json` from REAPER's own API: tracks and names, tempo/time-signature markers,
     project markers, items with position and length, and per take the notes, pitch range, first and last note in
     quarter notes and seconds, note channels, program changes, CC lanes, pitch bend, pressure and text events.
   - All 41 imports finished. REAPER was terminated 21 s after start, as soon as the script wrote `reaper-done.txt`.
     No project was saved.
4. `scripts/daw/reaper_report_compare.py` compared each report with `tests/oracles/smf_reader_independent.py`, the
   independent SMF reader also used by the MG-295 oracle. The result is in `comparison.json`.
   CTest `governance.daw_reaper_reports` repeats this comparison without REAPER.
   The production exports also pass the MG-295 oracle on their stems.json (`oracle-production.log`, mismatches=0).

## Results (41 files)
REAPER and the independent reader agree on all 41 files for every one of these:
- track count: one REAPER track per SMF track with channel events, and no empty tracks;
- note count, lowest and highest key, first note-on position, and the note channels;
- first note-on in seconds, which checks REAPER's tempo map end to end;
- program changes (position, channel, program);
- CC lanes (number, count, first and last value), pitch bend and channel pressure counts. Examples:
  - keyswitch/lanes song: CC11 x65 on drums, 4 bends and 9 channel-pressure events on bass (78 lane events); the
    keyswitch notes arrive as notes at key 24;
  - cc-basic and the user articulation map also agree;
- tempo and time signatures: for example, the tempo/meter song gives 100 BPM 4/4 at 0, 89.999955 BPM at 32 QN
  (measure 9, 19.2 s), and 3/4 at 48 QN (measure 13, 29.866672 s);
- marker meta events, which arrive as project markers with the same names and positions (intro, verse, chorus, ...).

## Findings (real, observed; not fixed here)
1. **Track names in single-track files (29 files: every stem and every per-track bundle file).**
   - REAPER cannot expand a file with only one data track, so it puts it on one track. It names that track after the
     first track-name event in the file, which is the song title on our conductor track ("Untitled", "Tempo meter
     check"). The instrument name on the second track is not used.
   - Notes, tempo, markers, programs and controllers are still correct. Full-song files get the right names.
   - Fixing this means changing the bytes of the stem and per-track exports. Their fingerprints are pinned in
     stems.json and the historical tests, so it needs an explicit format/version decision.
2. **Same-key overlapping notes (6 files show a moved last note-off).**
   - Some generated parts start a note while the same key is still sounding on that channel. For example, trance
     strings have 68 such pairs, and jazz drums have 8.
   - MIDI cannot represent this unambiguously. REAPER ends the sounding note when the key is struck again, and the
     next note-off ends the new note.
   - Note counts and starts still agree, but those notes' durations change. The last note-off moves, for example
     from 576.0875 to 575.989583 QN for trance strings, and from 127.875 to 127.791667 QN for jazz drums.
   - 25 of the 41 files contain such pairs (`same_key_overlaps` in `comparison.json`). The other 19 files hide the
     effect because the last note is unaffected.
   - The ambiguity comes from our output. Resolving it at export (for example, ending the earlier note where the
     later one starts) would change every affected song's bytes and historical hashes. It is left for a scoped,
     versioned follow-up.
3. **Item length (informational).** REAPER ends each item at the end of the bar that holds its last event, not at
   our End Of Track. For example, synthwave items end at 80 QN while End Of Track is at 96 QN, and stems end at 80 QN
   instead of the song end. Every item starts at 0, so the stems stay aligned. Only the trailing silent bars are not
   kept as item length.

## Render (optional, not listening evidence)
`synthwave-295.mid` was rendered in the same run through ReaSynth on all 6 tracks (`render-synthwave-295-reasynth.json`):
WAV 24-bit 44.1 kHz stereo, 2,540,160 frames = 57.6 s (the song length). The sampled peak reaches full scale, so the
sum of six default ReaSynths probably clips. SHA-256 aca715e45d304ac9a01a56ccf1355aa7683106038178f4b8c1c2fb81df4af9f6.
The WAV is not committed. Nobody listened to it, and this says nothing about sound quality.

## Limits
- REAPER only. FL Studio, Ableton Live, Logic Pro and Cubase remain pending.
- The import dialog was answered by the watcher with the settings a user would pick for a full song. Other choices
  (merge to one track, no tempo map) were not tested.
- The report records summary values per take (counts, ranges, first and last positions), not every note. Duration
  changes from finding 2 are inferred from the moved last note-off together with the overlap pairs in the file.
- During the earlier probe launches and the one import run, REAPER showed its main window and evaluation window
  briefly, even though it was started minimized.

## Follow-up (2026-12-01)
The owner decided both findings: "Fix both, versioned". SMF export version 2 fixes them (commit 884a10d5; see
`docs/round3/migration.md`). The re-import of the version 2 exports, `../reaper-20261201T2140Z/`, shows no findings.
This run stays as the version 1 record; its `comparison.json` now names `smf_export_version` 1.
