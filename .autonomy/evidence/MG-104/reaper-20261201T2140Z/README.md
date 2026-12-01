# REAPER re-import of SMF export version 2, 2026-12-01 (MG-104, MG-295, MG-526)

This run checks the exporter fix for the two findings of `../reaper-20261201T2020Z/`. The owner decided both on
2026-12-01 in chat: "Fix both, versioned". The MG-104 record update was also the owner's call: "Re-freeze and
update" (the lead handles the baseline re-freeze and the ledger). The installation approval is quoted in the first run:
"install REAPER".

## What changed in the exporter (SMF export version 2, commit 884a10d5)
- Same-key, same-channel overlapping notes are resolved in the written file only: the earlier note ends one tick
  before the restart. Note count is preserved and the stored composition is unchanged.
- Stem and per-track bundle files name their tempo track after the part. The first track name REAPER sees is now the
  part's, while full-song files keep the song title.
- `stems.json` is now version 2 with `smf_export_version` 2. The bundle manifest and the reproducibility manifest carry
  `midiExportVersion` 2.
- Version 1 bytes remain reproducible: frozen fingerprints pin version 1 explicitly. Details are in
  `docs/round3/migration.md`.

## Method (same as the first run)
- REAPER 7.86/x64 is the same portable install (installer SHA-256
  02af50cc5c5417b92efde1e8fbdb4f37564e8545c3da409782ecbe7c0e90df76, signed by Cockos Incorporated).
- The same 41 exports were rebuilt by the version 2 Release CLI with the same commands (`export-commands.log`) and
  staged in `inputs/` (`manifest.json` declares `smf_export_version` 2).
- There was ONE launch: `scripts/daw/run_reaper_import.ps1`, minimized, watcher on, 300 s cap.
  - The watcher answered "MIDI File Import" 41 times (Expand tracks, tempo map and markers).
  - The script finished all 41 imports; REAPER was terminated after 14.3 s and nothing was saved
    (`reaper-run.log`, `reaper-done.txt`).
- `comparison.json` comes from `scripts/daw/reaper_report_compare.py` against the independent SMF reader.
- The production exports also pass the independent MG-295 oracle with the project notes
  (`oracle-production.log`: mismatches=0 on all five). For version 2 it also checks the part-named tempo track of every
  stem, zero same-key overlaps, and that the written notes equal the stored notes resolved by the rule.

## Results (41 files)
- **Findings gone.** 0 known findings and 0 disagreements:
  - Every stem and per-track file now opens in REAPER as a track named after its part ("drums", "bass", ...).
  - No file has same-key overlapping notes. REAPER's note counts, starts and ends agree with the file. For example,
    the trance strings' last note-off is at 575.989583 QN in both, and the jazz drums' at 127.875 QN in both.
- **Unchanged agreement.** Track count, note counts, key ranges, channels, first note in seconds, program changes,
  controller lanes (CC11 x65, 4 bends, 9 pressure events), keyswitch notes at key 24, tempo and meter (90 BPM at 32 QN =
  19.2 s, 3/4 at 48 QN = 29.866672 s) and markers all agree.
- **Informational.** Items still end at the last bar with content rather than at End Of Track. Everything starts at
  0, so stems stay aligned.

CTest `governance.daw_reaper_reports` accepts the version 1 findings only for the version 1 run and requires the
newest run to be version 2 with no findings.

## Limits
- REAPER only. FL Studio, Ableton Live, Logic Pro and Cubase remain pending.
- There was no render in this run and no listening.
- The watcher kept REAPER minimized, but its windows still appeared briefly on the owner's screen.
