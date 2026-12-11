# Steer 12: REAPER as a fully automated DAW check

Owner direction, verbatim: "automate daw work with reaper scripts". Also: "i dont want any manual steps in ableton".
Status: written under a deadline. Sections marked PARTIAL need a second pass. Doc-only; nothing was run.

## 1. What exists today (origin/main and origin/round8/integ, same files)

- `cmake/owner/reaper_import.cmake` (MG-865, owner tool, not a build or CTest step).
  - Usage at :4-5: `-DREAPER -DJOBS -DOUT_DIR [-DRENDER] [-DTIMEOUT=300] [-DDRY_RUN=ON]`.
  - Starts REAPER once as `<reaper> -nosplash -new <lua>` (:84-85), job list in env vars MG_REAPER_JOBS, MG_REAPER_DONE, MG_REAPER_RENDER (:75-81).
  - Timeout capped at 300 s (:26-29). Exit 0 only when the done marker exists (:88-111). No REAPER: SKIPPED, exit 4 (:30-37).
  - Manual step, stated at :12-14: REAPER's "MIDI File Import" question (expand tracks, tempo map, markers) is answered by the owner once with "Don't ask again", or by hand during the run.
- `docs/lab/engineering/owner-tools/daw/reaper_import_check.lua` (ReaScript, Lua).
  - Imports each SMF with `reaper.InsertMedia(midi, 1)` into a cleared project (:195-204; clear at :68-75).
  - Report per file (:148-193): REAPER version, tempo/time-signature markers, project markers, tracks, items, takes.
  - Per take (:80-146): note count, pitch range, first note and last note end (QN and seconds), channels, program changes, CC lanes (count, first/last value), other channel events, text/sysex counts. It does not list every note.
  - Optional render (:206-224): ReaSynth on every track, WAV via RENDER_* keys and action 42230.
  - Quits without saving (:249-258): opens an empty project with the `noprompt:` prefix, then action 40004.
  - No edit, no MIDI export.
- CTest `governance.daw_reaper_reports`: registered in `tests/repo_check/batches/r6-280.cmake:24-26` (pointer comment in `tests/governance/CMakeLists.txt:35-36`).
  - Runs `mg_repo_check daw-reaper-reports .autonomy/evidence/MG-104`; implementation `tools/repo_check/checks/daw_reports.cpp` (header :1-24, entry :1043).
  - Compares stored REAPER reports with the independent SMF reader `tests/oracles/fileformat/smf.cpp` (MG-861). No REAPER needed. Requires the newest run to be SMF export version 2.
- Guide: `docs/lab/reference/guides/daw-compatibility.md:16-23, 52-63`. Recorded: REAPER 7.86/x64 portable, evaluation licence, 41 files imported twice on 2026-12-01. Current SMF version 3 is not qualified in REAPER (:36-37).
- Round 8 plan (`round8/integ`, `docs/lab/engineering/rounds/round8/round8-master-plan.md`): OD-R8-12 (:32) reuse REAPER automation, no Ableton automation claim; section 3.5 (:182-198) asks for exact per-note reports, stems/clips, and a scripted edit with MIDI_GetNote/MIDI_SetNote/MIDI_Sort plus a host "Export Project MIDI" and reimport. It allows an owner export step if safe automation is not documented. Lua moves to `tools/daw/` (:198).
- Ledger on round8/integ: MG-1090 "F22-3 Scripted DAW edit and reimport compare" (scope: "scripted edit (MIDI_SetNote), host export or owner step, reimport and delta compare"). F41-C covers REAPER v3 records.

Manual steps today: (1) the one-time import dialog answer; (2) installing REAPER and choosing its path; (3) copying runs into evidence and running `mg_repo_check --write`. There is no edit and no export.

## 2. ReaScript capabilities (official sources)

Sources: ReaScript API page https://www.reaper.fm/sdk/reascript/reascripthelp.html (API), ReaScript overview https://www.reaper.fm/sdk/reascript/reascript.php (OV), changelog https://www.reaper.fm/whatsnew.txt (WN), https://www.reaper.fm/purchase.php (PU), https://www.reaper.fm/download.php (DL). The user guide PDF was not downloaded.

- Language: Lua 5.4 embedded, no download needed (OV). WN v7.0: update "from Lua 5.3.5 to Lua 5.4.6".
- Command line (WN v6.80): "support passing reascript on command line", example `reaper.exe projectfile.rpp scriptfile.lua`; also `-nonewinst` to run a script in a running instance. WN v7.62 adds `-peaktest`; WN v6.64 and v7.83 mention command-line renders and batch conversion.
  - PARTIAL: `-new`, `-nosplash`, `-renderproject`, `-batchconvert` and exit codes are documented in the user guide PDF and REAPER's own help, not in an HTML page I could read. The repo runner already uses `-nosplash -new <script>` and the 2026-12-01 runs worked on 7.86. Exit-code behaviour is not documented in what I read; the runner relies on a done marker instead, which is correct.
  - No headless mode was found in official HTML. REAPER opens a window; unattended use means a logged-in desktop session.
- Import: `InsertMedia(file, mode)`; mode 0 current track, 1 new track, plus flag bits (API). Multi-track SMF handling follows the import preference (the dialog).
- Notes and CCs (API): `MIDI_CountEvts`, `MIDI_GetNote`, `MIDI_SetNote` ("negative values ... will not be set"), `MIDI_InsertNote`, `MIDI_DeleteNote`, `MIDI_GetCC`, `MIDI_SetCC`, `MIDI_InsertCC`, `MIDI_DisableSort`, `MIDI_Sort`, `MIDI_GetAllEvts`/`MIDI_SetAllEvts`, `MIDI_GetProjQNFromPPQPos`, `MIDI_GetPPQPosFromProjQN`, `MIDI_SetItemExtents`.
- Tempo and metre (API): `GetTempoTimeSigMarker`, `SetTempoTimeSigMarker` (ptidx -1 adds), `SetCurrentBPM`, `CountTempoTimeSigMarkers`, `DeleteTempoTimeSigMarker`.
- Project and actions (API): `Main_openProject` ("noprompt:" suppresses the save prompt; "template:"), `Main_SaveProjectEx`, `Main_OnCommand`, `NamedCommandLookup`, `GetAppVersion`.
- Render (API): `GetSetProjectInfo` RENDER_SETTINGS (0 master mix), RENDER_BOUNDSFLAG (1 entire project), RENDER_SRATE, RENDER_CHANNELS, RENDER_TAILFLAG and more; `GetSetProjectInfo_String` RENDER_FILE ("render directory"), RENDER_PATTERN, RENDER_FORMAT (4-byte string allowed), RENDER_TARGETS. `TrackFX_AddByName(track, "ReaSynth", false, -1)` adds the built-in synth.
- MIDI export: no API function for "Export project MIDI" in the API page. The action opens a dialog. WN v6.79 lets the dialog set PPQN. Staff confirmation of a dialog-free path: not found (forum results were user posts, not staff).
  - Options: (a) a Lua SMF writer from `MIDI_GetAllEvts` (not a host export, per plan 3.5); (b) file-referenced MIDI items, where REAPER writes edits back to the .mid file on save (PARTIAL: needs verification on the owner's install; not confirmed from official HTML); (c) the export action with a once-set dialog. Recommend (b) if verified, else report (a) as "REAPER edit, MidiGenesis-written file" and never as host export.
- Known limits: the import dialog (handled once by preference); modal dialogs block a script; first-run prompts on a fresh portable install; the evaluation reminder at start (PARTIAL: the reminder is described only in non-official sources; whether it blocks `-new <script>` must be observed; the 2026-12-01 runs on the evaluation copy completed).
- Licence (PU, DL): "60 days of evaluation free, with full functionality" (PU). Discounted licence 60 USD (personal use, or revenue up to 20,000 USD, or education/non-profit); commercial 225 USD. A key may be on several computers if "you only use REAPER on one computer at a time" (PU). Nothing on automated, scripted or CI use; questions go to licensing@cockos.com (PU). Scripting needs nothing extra (OV: Lua embedded).

## 3. Proposed fully automated check

Inputs: the MIDI-lane songs (after the lane ends, read-only copies with sha256) and synthetic SMFs from the existing oracle fixtures (overlaps, CC/bend, tempo and metre changes, markers, format 0 and 1).

Lua steps (extends `reaper_import_check.lua`, moved to `tools/daw/` per F07):
1. Set the import preference in the script's own isolated portable REAPER profile (no dialog), or fail as `dialog_blocked`.
2. Import with `InsertMedia(file, 1)`; write the full report including every note tuple (track, channel, pitch, velocity, start/end QN).
3. Export or write back the untouched project: the REAPER round-trip file.
4. Apply the N2' edit script (same edits as MidiGenesis applies through CLI/MCP): transpose one section's notes by +2 with `MIDI_SetNote` inside `MIDI_DisableSort`/`MIDI_Sort`; swap one chord (pitch set of the notes in one bar of the chord track); change the tempo with `SetTempoTimeSigMarker`. Edits are defined in one shared JSON so both sides read the same script.
5. Export or write back: the REAPER-edited file.
6. Optional render: ReaSynth, RENDER_* keys, WAV (smoke test only).
7. Done marker, `noprompt:` empty project, quit.

Comparison, by the independent SMF reader (C++, `tests/oracles/fileformat`), four files: original (O), MidiGenesis-edited (M), REAPER round trip (R), REAPER-edited (E).
- O vs R: no loss; differences only in a declared normalisation list (PPQ rescale, item end, same-key overlap).
- O vs M and O vs E: the change is exactly the scripted delta; nothing outside the edited scope changes.
- M vs E: equal after declared normalisation.

Acceptance: zero unexplained differences per file; every edit present in both M and E; tempo map and markers equal; recorded REAPER version, settings and all sha256.
Failure classes: `not_run` (no REAPER), `dialog_blocked`, `timeout`, `import_loss`, `roundtrip_loss`, `edit_mismatch`, `scope_leak`, `export_not_host` (writer fallback used), `render_failed`.

Where it runs: the owner's Windows machine only, as an owner tool outside CTest and CI. Stored reports are re-checked without REAPER by an extended `governance.daw_reaper_reports`.

Claims allowed: "REAPER <version> imported, edited by script and wrote back these files with these differences." Not allowed: any Ableton Live claim, listening or quality claims, or "DAW-ready" in general.

## 4. Plan and owner decisions

Plan (PARTIAL sizing): (1) full per-note report and four-file comparer in `mg_repo_check`, about 1 day; (2) Lua edit and write-back steps plus a shared edit JSON, about 1 day; (3) verify the export route on 7.86, about 0.5 day of owner-machine runs; (4) run on synthetic SMFs, then the MIDI-lane songs, about 0.5 day. Fits MG-1090 (F22-3) and F41-C.

Owner decisions:
1. Install: keep the existing REAPER 7.86 portable or name the path; no new install by agents. Under the "no automatic downloads" rule the owner installs; tools never download.
2. Licence: evaluation copy past 60 days, or buy the discounted licence (60 USD, if eligible) or commercial (225 USD).
3. Lua as the host-required script language (already the plan's ReaScript exception).
4. Allow the script to set REAPER's MIDI import and file-write-back preferences in an isolated portable profile, so no dialog remains.
5. If no dialog-free host export exists: accept the file write-back route, or the Lua writer reported as not a host export.
