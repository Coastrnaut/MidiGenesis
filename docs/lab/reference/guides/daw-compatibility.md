# DAW compatibility (MG-104)

## Automated (verified on every build)
`oracle.export_bundle` (the C++ oracle `mg_oracle_bundle`, tests/oracles/fileformat, MG-861) parses each exported
bundle with an SMF parser written independently of the product reader (standard library only, no product code) and checks: type 1, PPQ, initial tempo, identical end-of-track tick on all
tracks (synchronization), balanced note on/off per track (no stuck notes), note count vs manifest,
per-track files carrying the same tempo map, WAV format/duration, and every manifest SHA-256.

## Observed DAW imports
| DAW | Installed on reference host | Import observed | Result |
|---|---|---|---|
| FL Studio | no | no | pending |
| Ableton Live | yes: 12.4.16 Standard, licensed by the owner (automated check approved 2026-12-02) | no: attempted 2026-12-02, not completed (screen capture blank, control surface never selected) | pending |
| Logic Pro | not available on Windows | no | pending (macOS only) |
| Cubase | no | no | pending |
| REAPER | yes: 7.86/x64 portable, evaluation licence (owner approved 2026-12-01) | yes, 2026-12-01, automated ReaScript import (41 files, twice) | observed: with SMF export version 2, tracks and names, notes (counts, ranges, starts, ends), programs, controller lanes, tempo/meter and markers all agree with the independent reader |

No result is claimed for a DAW until its import has been observed and recorded. The REAPER results are in
`.autonomy/evidence/MG-104/reaper-20261201T2140Z/` (SMF export version 2) and
`.autonomy/evidence/MG-104/reaper-20261201T2020Z/` (version 1, first run). Each holds README.md, reports/ and
comparison.json. CTest `governance.daw_reaper_reports` re-checks the committed reports against the independent reader
without REAPER, and requires the newest run to be version 2 with no findings.

### REAPER findings and their fix
- Version 1 findings, now fixed in SMF export version 2 (owner decision 2026-12-01: "Fix both, versioned"; see
  `docs/lab/engineering/rounds/round3/migration.md`):
  - Single-track files (stems, `tracks/NN_*.mid`) imported under the song title. Version 2 names their tempo track
    after the part.
  - Same-key overlapping notes were shortened by REAPER. Version 2 ends the earlier note one tick before the restart in
    the written file, so REAPER and the file agree. The rewrite is reported, not silent: `SmfExportReport` lists each
    one and `midigenesis export` prints a `midi_rewritten:` line per rewrite (research mismatch item 10). Since MG-830
    every MIDI export path reports it the same way: `midigenesis generate --out`, `midi-export`, `mgl compile --out`,
    `midigenesis_ws export` and `album export` print an `export_report: <file> items=N` block on standard error
    (`midi_rewritten:`, `midi_key_approximated:` and `export_drop:` lines; nothing when the file changed nothing), and
    the MCP tools `export.midi` and `song.export` return the same lines in the result field `export_report`.
- SMF export version 3 (chore RP-178, 2026-12-04; current; files that differ from version 2 only, the REAPER runs above
  stay version 2 evidence):
  - A modal key is written with its parent scale's key signature (D dorian: no sharps or flats, minor flag) instead of
    the tonic's major signature, plus a text event `mg:key D dorian` that `midigenesis_ws import` reads back.
  - Bank select (CC0/CC32) is written before the program change at the same tick, and import keeps the first tick-0
    program as the track program, so no extra `program 0` is written.
  - A song that declares no key or tempo (an imported file without those events) is written without a key signature
    and without a tempo event; readers then apply the SMF defaults (C major, 120 qpm).
- Import (MG-830): markers become song sections (label from the marker text, start at the bar line, a marker inside
  a bar moves to the next bar line with `import.marker_misaligned`); key signatures on any track become the song key
  (tick 0) or key changes, with the exact mode read back from `mg:key`. A marker or key that cannot be used is listed
  (`import.marker_unused`, `import.key_conflict`, `import.key_misaligned`, `import.key_unsupported`,
  `import.key_text_ignored`); a file without a key signature keeps the undeclared default (no key is invented).
- Still observed (informational): items end at the last bar with content rather than at End Of Track. All items start
  at 0, so files stay aligned.

### Re-running the REAPER check
1. Make the exports, write a jobs file (`<input .mid>` TAB `<output .json>` per line), then run
   `cmake -DREAPER=<reaper.exe> -DJOBS=<jobs.tsv> -DOUT_DIR=<dir> -P cmake/owner/reaper_import.cmake`
   (add `-DDRY_RUN=ON` to see the plan without starting REAPER). This starts REAPER once with a 300 s cap
   (`-DTIMEOUT`, at most 300). The import script writes the reports and a done marker, then quits REAPER itself
   without saving; if REAPER does not exit, the timeout stops it. The runner does not drive REAPER's windows: set
   REAPER's "MIDI File Import" question once to expand tracks, import the tempo map and import markers (tick all three
   and "Don't ask again"), or answer it by hand while the run waits. Without REAPER the runner prints `SKIPPED`
   (exit 4) and starts nothing.
2. Put the inputs (with `inputs/manifest.json`) and `reports/` in `.autonomy/evidence/MG-104/reaper-<timestamp>/`,
   then run `mg_repo_check daw-reaper-reports <run dir> --write` (the repository check program built with the tests;
   CTest `governance.daw_reaper_reports` checks every committed run).

### Checking one of your own exports in REAPER
1. `midigenesis midi-export song.mgproj --dir exports --name song`
2. `cmake -DEXPORT_DIR=exports/song -DOUT_DIR=<new dir> -DREAPER=<reaper.exe> -P cmake/owner/reaper_import.cmake` copies the
   song file and every stem, checks each against its SHA-256 in `stems.json`, and imports them all in one REAPER run. Add
   `-DPREPARE_ONLY=ON` to stop before REAPER starts.
3. `mg_repo_check daw-reaper-reports <new dir>` compares track count, names, notes, controllers, tempo, metres and markers.
4. Edit the song in the DAW, save it as MIDI and bring it back with `midigenesis_ws reimport` (see
   [the command line guide](../../../cli/README.md#from-the-daw-back-into-the-song)).

Not tested in a DAW: steps 2 and 3 with a folder written by the current `midi-export`. The automatic test
(`daw.reaper_schema2_exact`) uses reports written by hand, and step 4 is tested with files edited by the test itself.

### Re-running the Ableton Live check
1. Stage the Remote Script and a scratch project with the inputs (`<run>/inputs/manifest.json` lists the MIDI files
   and their sha256): `cmake -DACTION=stage -DOUT_DIR=<run dir> -DINPUTS=<run>/inputs -DPROJECT_DIR=<new scratch dir>
   -P cmake/owner/ableton_import.cmake`. Every sha256 is checked before anything is created; without Live's default
   Set the runner prints `SKIPPED` (exit 4).
2. Start Live, open `<scratch dir>/MidiGenesisCheck.als`, select `MidiGenesisCheck` as a Control Surface (Settings >
   Link, Tempo & MIDI), and wait: `cmake -DACTION=wait -DOUT_DIR=<run dir> -P cmake/owner/ableton_import.cmake`
   (at most 1800 s).
3. Close Live with "Don't Save", then `cmake -DACTION=cleanup -DOUT_DIR=<run dir> -DPROJECT_DIR=<scratch dir>
   -P cmake/owner/ableton_import.cmake` removes the staged script and the scratch project.
4. Compare with `mg_repo_check daw-ableton-reports <run dir> --write` (CTest `governance.daw_ableton_reports`).

## Manual check procedure (per DAW)
1. Export a bundle of the reference song with `midigenesis export <project> --dir <dir> --name <name>`
   (or the studio's File > Export bundle).
2. Import `full_composition.mid` (drag into an empty project, choose "import tempo/time signature" where offered).
3. Verify: tempo 128 BPM, 4/4, 160 bars; seven instrument tracks plus no empty extra tracks; drums on the
   percussion channel; section markers present; last note ends at bar 160; no notes hanging after stop.
4. Import one file from `tracks/` into a project at 128 BPM and confirm it lines up with the full file.
5. Record DAW name, version, OS, date, the checklist outcome and a screenshot path in
   `.autonomy/evidence/MG-104/daw-<name>.md`, then mark the real-validation sub-gate in the ledger.
