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
  `docs/lab/engineering/rounds/migrations.md`):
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

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

## DAW import checklist (MG-295)

This is the human procedure for the MG-295 acceptance item "actual DAW import if available". Automated tests
never perform or pass it: the CTest suite checks the files with an independent MIDI reader
(`oracle.production_midi`), while this check needs a person, a DAW and ears. Until the owner records a result in
`.autonomy/evidence/MG-295/daw-import-record.json`, the DAW import is **pending human validation**.

Status 2026-12-04: the record's `status` is still `pending_human_validation`. Two related runs exist: a REAPER 7.86
import observed on 2026-12-01 (`.autonomy/evidence/MG-295/daw-import-reaper.md`) and an automated Ableton Live 12
attempt on 2026-12-02 that imported nothing (`.autonomy/evidence/MG-295/ableton-20261202T0110Z/README.md`). Neither
replaces the owner's Ableton check.

### What to import

Each production export folder (`midigenesis midi-export ...` or File > Export production MIDI... in the studio)
contains:

| File | Purpose |
|---|---|
| `<name>.mid` | Full song, SMF format 1: tempo/meter/key/marker track plus one track per MidiGenesis track |
| `stems/NN-<track>.mid` | One file per track: the same tempo/marker track plus that track only; every stem ends at the song end |
| `stems.json` | Stem metadata (`mg.stems` v1): names, channels, programs, note counts, pitch ranges, tick ranges, fingerprints |
| `daw_import_checklist.md` | The expected values for *this* export, generated from `stems.json`; tick the boxes while checking |

Sample exports for the owner's check are written outside the repository to
`%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples` (see the evidence README for the exact commands).

### Ableton Live 12 (owner's DAW: Live 12 Standard)

Live's manual (S152, section 5.2 "MIDI Files") documents importing from the browser or Create > Import MIDI File:
in the Arrangement View the file lands at the insert marker, in the Session View in the selected clip slot, and the
data is copied into the Set. The manual page does not state how multi-track files, tempo or meter are handled, so
those are exactly what this check observes.

1. Create an empty Live Set. Note the Set tempo before importing (Live may keep its own tempo).
2. Arrangement View, insert marker at 1.1.1. Drag `<name>.mid` from the browser into the arrangement.
   - Record: how many MIDI tracks were created, their names and order, whether the Set tempo/time signature changed.
3. Undo, then drag all files in `stems/` at once (or one by one) to 1.1.1.
   - Record: each clip starts at 1.1.1 and all clips end at the same bar; clip names match the stem names.
4. Open a clip of a track that has keyswitches (export with `--articulations keyswitch-basic`).
   - The keyswitch keys appear as short notes just before articulation changes. Live names key 24 "C0" (middle C = C3);
     MidiGenesis and the checklist also print "C1" (middle C = C4). Both refer to the same key number 24.
5. Open a clip of a track with controller lanes (`--lanes ...`). In the clip's Envelopes box choose MIDI Ctrl and
   the controller (e.g. 11 Expression), Pitch Bend or Channel Pressure; the envelope follows the listed values.
6. Optional: load a General MIDI style instrument and play back; listen for obvious timing offsets. Sound quality is
   not part of this check.
7. Fill in the record below and in `daw-import-record.json`; only the owner sets `status` to `passed` or `failed`.

### Other DAWs (generic)

Any DAW that reads Standard MIDI Files format 1 can be checked the same way: import the song file, then the stems;
compare tempo, meter, bar count, track names/order, note counts (most DAWs show them in a list editor), keyswitch
keys by number, and controller lanes against `daw_import_checklist.md`.

### Record form

```
DAW and version:
Operating system:
Export folder and song sha256 (from stems.json):
Song file: tracks created / names / order / tempo / meter:
Stems: aligned at bar 1 / equal end / names:
Keyswitches visible at the listed keys:
Controller lanes visible with the listed values:
Differences observed:
Result (passed / failed):
Checked by, date:
```

### What the generated checklist states

The checklist that `midi-export` writes names one recorded import: REAPER 7.86, 2026-12-01, by script, on other files of an
earlier file version. The facts are in `tests/daw/records/reaper-import-2026-12-01.json`, taken from
[DAW compatibility](#daw-compatibility-mg-104), and a test compares the two. Nothing is stated for another DAW, and every
box of a new export is pending until a person ticks it.

### Known limitations

- Keyswitch profiles are generic examples; real sample libraries use their own keys (write a user map file).
- The independent reader proves the files follow the SMF structure and match `stems.json`; it does not prove any DAW
  interprets them in a particular way.

## Production MIDI export (MG-295)

`midigenesis midi-export` (and File > Export production MIDI... in the studio) writes a folder that is ready to
drag into a DAW. It works offline and never changes the project: articulation maps and controller lanes are
applied only to the exported copy.

```
midigenesis midi-export FILE.mid|FILE.mgproj --dir DIR [--name NAME]
        [--articulations none|keyswitch-basic|cc-basic|MAP.json] [--lanes LANES.json] [--exclude-muted] [--no-program-changes] [--song-marks]
        [--clips all|NAME,NAME=FIRST-LAST,...]
```

Output: `DIR/NAME/` with `NAME.mid`, `stems/NN-<track>.mid`, `stems.json`, `daw_import_checklist.md`. An existing
`DIR/NAME` is refused (exit 3), never overwritten; a failed export leaves nothing behind. Exit codes: 2 usage,
3 I/O, 4 input not readable, 5 invalid map/lanes/composition. With default options the song file is byte-identical
to the regular MIDI export (`generate --out`), and repeated exports are byte-identical.

### Articulation maps

Notes carry an articulation (normal, staccato, legato, accent, tenuto, marcato). A map turns it into keyswitch notes
or controller values:

| Profile | Writes |
|---|---|
| `none` (default) | nothing |
| `keyswitch-basic` | keys 24..29 (normal..marcato; 24 = C1 with middle C = C4, shown as C0 in Ableton Live), velocity 100, starting ppq/16 ticks before the note and ending at the note |
| `cc-basic` | controller 20 (undefined in the MIDI 1.0 controller table) with values 0, 20, 40, 60, 80, 100 at the note start |

Events are written before the first note of a track and then only when the articulation changes. Notes that start
together form a chord whose lowest note decides. A keyswitch never starts before tick 0 or before the previous
keyswitch on the same key ends (such keyswitches are counted as clamped). Percussion-channel tracks are never mapped.
A track that plays one of the map's keyswitch keys is refused (`articulation.keyswitch_collision`).

`midi-export --preview` lists these events before anything is written: each keyswitch with its key, bar and ticks, each
controller event with its value, and how many controller, pitch bend and pressure events each track will hold. It takes the
same options and refuses the same songs as the export; `--dir` is not needed.

User map (`mg.articulation_map` v1):

```json
{"format": "mg.articulation_map", "version": 1, "id": "my-strings", "lead_ticks": 20, "length_ticks": 10, "velocity": 64,
 "articulations": {"normal": {"mode": "keyswitch", "pitch": 0}, "staccato": {"mode": "keyswitch", "pitch": 1},
                   "accent": {"mode": "cc", "controller": 21, "value": 90}, "tenuto": {"mode": "none"}}}
```

### Controller lanes

`mg.controller_lanes` v1 (see `tests/fixtures/production/lanes_expression.json`):

```json
{"format": "mg.controller_lanes", "version": 1, "lanes": [
  {"track": 1, "target": "cc:11", "interpolation": "linear", "resolution_ticks": 60,
   "points": [{"bar": 1, "value": 0}, {"bar": 2, "value": 127}]},
  {"track": "Bass", "target": "pitch_bend", "points": [{"tick": 0, "value": 0}, {"tick": 960, "value": 4096}]}]}
```

- `track`: 1-based position or an exact, unique track name. `target`: `cc:N`, `pitch_bend` (-8192..8191) or
  `channel_pressure` (0..127). Controllers 0, 32, 6, 38, 96..101 and 120..127 are refused (bank select, data entry,
  RPN/NRPN, channel mode).
- `interpolation`: `step` (one event per point) or `linear` (one value per `resolution_ticks`, default ppq/8, rounded
  half away from zero, ending exactly on the last point); repeated values are dropped.
- Points are strictly increasing and inside the song. A lane overlapping existing events of the same target on that
  track is refused unless `"replace": true`. Limits: 1 MiB file, 64 lanes, 200,000 events.

### stems.json

With `--no-program-changes` no file holds a program change or a bank select (controllers 0 and 32). `options.program_changes` is then `false`, and the
checklist says that the sounds are chosen in the DAW; without the option that field is not written.

With `--exclude-muted`, muted tracks are left out of the song file, the stems and the clips. `stems.json` still lists them, with
`excluded: muted` (also when the track is empty). A kept track then stands in the song file after the kept tracks before it, and
`song.tracks` is the number of tracks in the file. When only muted tracks hold music the export is refused
(`production.empty`). Without the option every track is in the song file. Solo has no effect on the export.

Song: title, ppq, bars, end tick, duration, tempo and meter changes, options used (full articulation map; per lane
track, target, interpolation, event count and `replace`), song file fingerprint. Per track:
file (or `excluded`: `empty` / `muted`), name, role, `muted` flag, channel (1..16), program and General MIDI name, note count
(keyswitches excluded), keyswitch count and clamps, mixed chords, articulation controller events, pitch range, first
and last event tick, duration, SHA-256 and size, lanes applied.

`--clips` (also `studio export --format production --clips` and the box "One folder of clips per section" of the guided export) writes
clips: `all` for every section with bars, in song order, or a list of section names and `NAME=FIRST-LAST` bar ranges. A name that comes
twice is numbered from 2 on (`chorus`, `chorus 2`), and the numbered names are accepted in a list. Each clip is a folder
`clips/<name>/` with one file per track that plays in it; `stems.json` lists the clips under `clips[]`.

A clip (a section written as its own file) starts with the program, the held pedal, the pitch bend and the channel pressure
that the song has at that moment. `clips[].start_state` lists a bend or pressure that was carried over; other controllers in
force are listed in `controller_state` and not written.

### Verification

- `oracle.production_midi` / `oracle.production_midi_fixture`: an independent standard-C++ SMF reader
  (`tests/oracles/fileformat/smf.cpp`, MG-861) re-derives every metadata value, keyswitch and lane event.
- Real DAW import: human-only, see [DAW import checklist](#daw-import-checklist-mg-295).

## Instrument preview and the optional FluidSynth backend (MG-294)

MidiGenesis renders audio with its own original oscillator synth by default. Optionally, the studio can render
through a FluidSynth library and a General MIDI SoundFont that **you install yourself**. MidiGenesis never
downloads, bundles or links FluidSynth or any SoundFont, and it makes no network connection for this feature.

### Preview a track's instrument

Open the **Instrument preview** dock (bottom area, next to Quality/Variations/Jobs/Evaluation):

| Control | Purpose |
|---|---|
| Preview track | The track to audition |
| General MIDI program | The track's program (1-128 with its GM family); choose another to audition it |
| Preview mode | *Short phrase* (two bars around the track's median pitch; drum tracks play their own most used keys) or *Track excerpt* (the track's first four bars) |
| Preview instrument / Stop | Render the preview with the active backend and play it |
| Apply program to track | Writes the chosen program to the track as one undo step (refused for locked tracks) |

The preview uses exactly the same backend, MIDI channel, bank and program as a full render, so the instrument
you hear in preview is the instrument of the export ("same instrument": identity
`<instrument set>|ch<channel>|bank<bank>|prog<program>`, bank 128 on the drum channel).

### Optional FluidSynth backend

1. Install FluidSynth 2.x (Windows x64 zip from the official FluidSynth GitHub releases) and a GM SoundFont
   whose license you have reviewed, in a folder of your choice. Do not put them in the MidiGenesis install or
   repository.
2. In *Audio backend*, set the absolute path of `libfluidsynth-3.dll` and of the `.sf2` file.
3. Enter the SoundFont license you reviewed and the approver, then **Record SoundFont approval**. This writes an
   approved entry with the file's SHA-256 to the per-user manifest `soundfonts.json` (in the MidiGenesis
   application-data folder, next to the settings). A changed file has a different SHA-256 and is no longer
   approved.
4. **Apply**. The status line shows `FluidSynth <version> with <SoundFont>` or the reason for the fallback.

Transport playback, instrument previews and bundle WAV export then use FluidSynth; the bundle records the
instrument set (`fluidsynth-<version>/<file>#<sha256 prefix>`). Reverb and chorus are off and rendering is
single-threaded so renders are reproducible for a given library build and SoundFont.

#### Fallback reasons

The original oscillator is used, with a reason, when: FluidSynth is not configured; the library path is missing,
relative or not a `.dll`; the file is not a valid x64 library or cannot be loaded; required entry points are
missing; the version is older than 2.0; the SoundFont is missing, invalid (no RIFF `sfbk` header, over 1 GiB) or
not approved; or FluidSynth cannot load the SoundFont.

The library is loaded only from the configured absolute path; its own folder and the Windows system folders are
searched for its dependencies (not the current folder or PATH). Invalid images are rejected before loading, and
Windows error dialogs are suppressed during loading.

#### Limitations

- Paths with non-ASCII characters may not be accepted by FluidSynth's SoundFont loader on Windows.
- The CLI (`midigenesis`) is core-only and always uses the oscillator.
- Audibility, sound quality and a check on your own speakers are for you to judge; MidiGenesis records only
  measured render facts.

### Developer validation

- Default tests need no FluidSynth: a mock entry-point table (`test_fluidsynth_backend`, `core.fluidsynth_standalone`)
  and original substitute libraries `fake_fluidsynth*.dll` (`test_fluidsynth_loader`, `test_instrument_preview`,
  `fluidsynth.tool_selftest`).
- Opt-in real test: configure with `-DMIDIGENESIS_FLUIDSYNTH_LIBRARY=<dll> -DMIDIGENESIS_SOUNDFONT=<sf2>
  -DMIDIGENESIS_SOUNDFONT_MANIFEST=<approval manifest>` and run `ctest --preset windows-msvc-release -L real-fluidsynth`.
- Evidence tool: `fluidsynth_tool render --library <dll> --soundfont <sf2> --manifest <json> --out <dir> --pieces 3`
  writes WAVs (not committed) and `report.json` (versions, SHA-256, durations, peak/RMS, non-silence,
  identities, re-render determinism).

License review: `docs/lab/engineering/licenses-review/review-register.md` rows 14-15 and `docs/licenses/THIRD_PARTY_NOTICES.md`.

<!-- The two parts below were pages of their own (docs/lab/reference/production/round-trip.md and piano-roll-tools.md) until 14 December 2026; their text is unchanged except for heading levels. -->

## What survives an export and an import

A MIDI file or a score holds less than a song. This page says what comes back when you import a file that was exported here.

### MIDI

Export, import and export again: the two MIDI files are equal, byte for byte, with three exceptions. A track without notes and
controllers has nothing that an import could keep, so it is missing from the second file. A song without a title gets the name of the
file when it is opened. And when two notes of one key start
together, the export moves one of them by a tick (it says so in its report); note ends of one tick can then stand in another order
in the second file, with the same music. From then on nothing changes.

Not in the file: articulations (a DAW gets them as keyswitches or controllers with `midi-export --articulations`), mute and solo.

Opt-in: `--song-marks` writes the chords and the role of each part as text events. An import reads them back, other programs
ignore them.

```text
midigenesis export song.mgproj --dir out --song-marks
midigenesis midi-export song.mgproj --dir daw --song-marks
midigenesis studio export --input song.mgproj --format mid --song-marks --out out
```

A chord mark that was damaged is left out and named in the import warnings (`import.chord_text_ignored`). When two marks name
different roles for a part, neither counts and the role follows the sound, as without marks. The text of an AI mark stays in the
song's information after an import.

### Score

`midigenesis` reads MusicXML scores (`.musicxml`, `.xml`) wherever it takes a MIDI file. Tied notes become one note. Keys, metres,
tempo, dynamics, chord symbols, staccato, accent, tenuto, marcato and drums are read. Grace notes, repeats, lyrics, slurs and
other signs are not; each is listed. Compressed scores (`.mxl`) are refused: save the score as `.musicxml` first.
A note, rest or step with a wrong length is left out and named, and so is a note without a readable octave. The metre of the first
part holds for the whole song; another metre in a later part is named.

```text
midigenesis score-check song.mgproj
score notes=812 kept=805 f1=0.9914
loss bar 5, part 2 "Pad": C4 at tick 7680 lasts 240 instead of 480 ticks
```

The command writes the score of the song, reads it back and lists the differences: the first five of every kind in every part and
how many more there are. `--json` lists all of them. `kept` counts the notes that come back with the same pitch, start and length.
Notes of one part that start together share one loudness in the score, so a soft hi-hat under a loud snare comes back louder.
`notation` lines are mistakes in the score itself:

| Finding | Meaning |
|---|---|
| spelling | a note of the key is written on the line of another note, such as F for E# in F# major |
| overfull bar | a voice holds more than its bar |
| broken tie | a tie does not reach a note of the same pitch |

### Exporting what you hear

`--exclude-muted` leaves muted tracks out; the export report names them. The export is refused when nothing would be left. Solo is
for listening and never changes an export.

The guided export in the studio looks at the folder again before it writes. When a listed file appeared, went away or was changed
since the list was shown, it writes nothing and shows the new list.

`studio export --export-report` writes `song.mid.export_report.json` (or `song.musicxml.export_report.json`) beside the file. It
lists what the file says differently and names the version of the song it came from. With `--format package` the version is added
to the package's own report.

## Piano roll tools

These tools belong to the layered piano roll of the Edit page. They change what you see or help with one edit at a time.
Nothing is written to the song until a note is changed, and every change is one undo step. The buttons stand at the right
end of the tab row above the roll.

### Only the drums you use

More, Only used drum rows, folds a drum track: the roll shows one row for each drum that has a note, the highest key on
top, with its number and name ("36 Bass Drum 1"). More, Add a drum row, adds the row of a drum that has no note yet, so you
can draw on it. Notes of other tracks whose row is not shown cannot be selected in this view, so no command changes them
unseen; a selected one is let go when folding starts. Switching it off, or making another instrument active, shows all rows at the place where you were.

### A time range

Hold Alt and drag over an empty place to set a time range. Ctrl+Alt+Shift+Right and Ctrl+Alt+Shift+Left move its end by one
grid step, also through empty bars (by one beat when snapping is off). Without a range they start from the selected notes.
The notes that start in the range are selected. L plays the range in a loop, or the selected notes when there is no
range; Shift+L ends the loop. (Ctrl+L switches the loop of the transport, and Ctrl+Shift+L the Professional level.) Escape
removes the range. Jumping to another place and moving the playhead never change it.

### Moving notes to the grid, with swing

More, Move notes to the grid, works on the selected notes, and only on those that start in the time range when there is one.
Straight moves each note to the nearest grid line. The swing entries put every second grid position later: 50 % is straight,
66 % is close to a triplet feel. The new places are shown first, with a list that says for each moving note how far it moves
and why. Enter applies it, Escape drops it. Notes that stay are only counted.

The grid is the one of the roll. The Snap button switches snapping on or off for drawing, moving and resizing; holding Alt
does the opposite for one drag.

### Velocity

- More, Set velocity, gives all selected notes one value from 1 to 127.
- In the velocity lane, R makes a straight ramp from the first to the last selected note by time, so the notes of a chord are
  equally loud. Shift+R goes by the order of the notes, the lower note of a chord first, so a chord rises too.
- E and Shift+E show the same two ramps without applying them. The old and the new value stand beside each note that
  changes. Enter applies exactly these values, Escape drops them. A new selection drops them too.

### New and moved notes

- A new note gets the length of the note you moved or resized last. Before that it is one grid step long. Dragging still
  sets the length by hand.
- More, Hear notes while dragging them, plays a note with the sound of the active track each time it reaches another key.
  It is off at the start.

### Going back

- U goes back one zoom step, up to 50 steps.
- Shift+U brings back the earlier selection, up to 50 steps. It does not touch the song; Ctrl+Z still undoes edits. Notes
  that are gone or locked are left out.

### All tracks for a moment

The roll normally edits the active track only. Hold the All tracks button to edit the notes of every visible track until you
let go, or click it to do so for one edit. Locked and hidden tracks stay out. Afterwards the tracks you could edit before
are back. An edit that changes several tracks at once still asks you to confirm with Enter.
