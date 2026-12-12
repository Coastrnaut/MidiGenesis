# RP-178 area 3: MIDI import/export, audio render and file formats
Tree: research/paper b12537c8 (main f75e3cb3) | Programs: Release build of 2026-12-04 11:19 (reports source a77af73-dirty; main was 3c6faaa9) | Date: 2026-12-04 | Auditor: area 3

Scratch: `out/rp178/area3/` (edge-file generator `mkedge.py`, SMF reader `smfinfo.py`, compare `cmp.py`, summary
`brief.py`; 37 hand-made SMF files in `edge/`, imports in `imp/`, re-exports in `rt/`, legacy CLI outputs in `leg/`).
Every run used `timeout 120`, the scratch profile and `QT_QPA_PLATFORM=offscreen`. No run hit the timeout. The
slowest import took 1.1 s.

## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
|---|---|---|---|---|
| W3-01 | `midigenesis_ws compose` then `export --format mid|mgproj|json` | yes | partial | tests/workspace_cli.cmake; propose `cli.ws_export_reports_rewrites` (F3-04) |
| W3-02 | Re-import the exports with `midigenesis_ws import` (mid, mgproj, json) | yes | partial | core.workspace_legacy_import_check; json one-way (F3-06) |
| W3-03 | Round-trip compare (notes, tempo, meter, key, names, channels, programs, drums ch10, overlaps, zero-length, end) | yes | partial | midi.roundtrip_probe_*; markers and key changes are lost (F3-01, F3-02) |
| W3-04 | Legacy `midigenesis generate --out .mid --project` and `export`, `midi-export` | yes | covered | cli.export_midi_rewritten*, cli.midi_export*, oracle.production_midi |
| W3-05 | Format 0 / format 1 / format 2 import | yes | covered | test_midi format0RunningStatusAndNoteOffVariants, format0MultiChannelSplit |
| W3-06 | Running status, note-off as velocity 0 | yes | covered | test_midi format0RunningStatusAndNoteOffVariants |
| W3-07 | SMPTE division, empty, garbage, truncated, header only, meta overrun, missing EOT, unknown chunk | yes | covered | test_midi malformedFixtures, unknownChunkSkipped, seededFuzzNeverCrashes |
| W3-08 | No tempo, tempo changes, absurd tempo (1 µs/quarter) | yes | partial | no test for implausible tempo (F3-09) |
| W3-09 | 3/4, 7/8, meter change mid-bar, meter 0/1, denominator 2^9 | yes | partial | import.meter_misaligned tested; bad meters silently changed (F3-09) |
| W3-10 | Key signature at tick 0, key change, key on track 2, modal keys | yes | partial | core.r6_export_drop_report (export side only); import side none (F3-02, F3-03) |
| W3-11 | Huge delta (2^28 ticks), 64 and 1000 tracks, SysEx, lyrics/text/markers | yes | partial | test_midi importWarningsNoSilentLoss; markers none (F3-01) |
| W3-12 | Same-pitch overlap, zero-length, dangling note-on, notes ending at End Of Track | yes | covered | core.smf_overlap_report, test_midi |
| W3-13 | Bank select + program change at tick 0 | yes | none | propose `core.smf_bank_select_order` (F3-05) |
| W3-14 | Legacy `render` (oscillator) incl. too long, existing target, missing folder, wrong extension | yes | partial | cli.render; no overwrite/extension test (F3-10) |
| W3-15 | FluidSynth + SoundFont render, no SoundFont configured | code-only (no SoundFont on host; none downloaded) + mock tests run | covered | test_fluidsynth_backend, test_fluidsynth_loader (flaky, F3-11), core.fluidsynth_standalone |
| W3-16 | Studio window: import a .mid | code-only | none | no studio action exists (F3-07) |
| W3-17 | DAW compatibility doc vs behaviour (docs/guides/daw-compatibility.md) | yes (doc vs runs) | partial | governance.daw_reaper_reports; doc claim "the rewrite is reported, not silent" holds only for `midigenesis export` (F3-04) |

## Findings

### F3-01 [major] MIDI import silently drops section markers, so a MidiGenesis song loses its sections after one round trip
- Impact: anyone who exports a song to .mid (or edits it in a DAW) and imports it again loses the whole section structure (intro/build/theme/...). Section-aware critique, compose and arrangement tools then work on an unsectioned song. The import says nothing.
- Reproduction (run): `midigenesis_ws export ws1 --branch parallel/batch-7 --out song.mid` → the conductor track has 6 marker (FF 06) events (intro, build, theme, breakdown, ...); `midigenesis_ws import song.mid --into imp_mid --json` → `"dropped": [], "warnings": []`; `midigenesis_ws export imp_mid --out rt_mid.mid` → the conductor track holds only name, meter, tempo, key and End Of Track (no FF 06). The same happens with the hand-made `edge/markers_lyrics.mid`: the lyric and text events are reported (`import.meta_unsupported x2`), the two markers are not.
- Expected: markers become sections (label from the marker text, start bar from the tick), or at least they are listed under `dropped`.
- Actual: FF 06 is excluded from the "unsupported meta" count and is not converted, so it vanishes without a word.
- Location: src/midi/smf.cpp:429 (0x06 skipped in the drop check); src/midi/smf.cpp:317 (export writes it); smfToComposition never fills `c.sections`.
- Fix: in smfToComposition collect FF 06 from track 0 (and from format-0 track) into `c.sections` (bar = `tickToBar(tick).bar`, label = text; end = next marker or song end). A marker off a bar boundary gets an `import.marker_misaligned` warning. Remove 0x06 from the silent skip list if not converted.
- Acceptance test: `core.smf_marker_sections`: compose → export .mid → import → the section labels and start bars equal the original; a misaligned marker yields `import.marker_misaligned`. Fails now (0 sections after import).
- Dedup: new

### F3-02 [major] MIDI import drops key changes and any key signature not at tick 0 of track 0, then uses C major without a warning
- Impact: a user imports a song in D major whose key signature sits on the bass track (common in format-1 files from DAWs), or a song with a modulation. The workspace says C major (or keeps only the first key). Harmony analysis, generators and critique then work in the wrong key. No warning or drop entry.
- Reproduction (run): `midigenesis_ws import edge/key_change.mid --into imp/key_change --json` (C major at 0, D major at tick 1920) → `"warnings": [], "dropped": []`; re-export → only `FF 59 00 00` (C major) at tick 0. `edge/key_in_track2.mid` (Eb minor, FF 59 FD 01 on track 2) → re-export has `FF 59 00 00`: C major invented.
- Expected: every key signature becomes `c.key` (first one) or a `keyChanges` entry, whichever track it is on; anything not kept is listed under `dropped`.
- Actual: only `ti == 0 && tick == 0` is read; others are ignored silently.
- Location: src/midi/smf.cpp:395-400
- Fix: accept 0x59 from any track; the earliest becomes `c.key`, later ones become `c.keyChanges` at `tickToBar(tick).bar` (warn `import.key_misaligned` if not on a bar). When two tracks disagree at the same tick, keep track 0 and warn. When no key signature exists, leave the "invented key" case to the queued OPP-14 chore.
- Acceptance test: `core.smf_import_key_changes`: key_change.mid → `keyChanges` holds D major at bar 2; key_in_track2.mid → key Eb minor; neither produces C major. Fails now.
- Dedup: new (another case next to the queued chore "SMF invented key/tempo" / round7 OPP-14, which only covers files that declare no key)

### F3-03 [major] Modal keys are written as the tonic's MAJOR signature (D dorian → 2 sharps), and re-import turns the song into D major
- Impact: DAW score views and notation spell every C and F wrongly for a D dorian song (C major notes shown against a D major signature). On re-import the song becomes D major for analysis, generators and critique. The legacy `generate --out` and `midigenesis_ws export` say nothing. Only the bundle's export_report.json lists it.
- Reproduction (run): `midigenesis generate --seed 3 --key D:dorian --out leg/dorian.mid` → key signature `FF 59 02 00` (D major); `midigenesis_ws import leg/dorian.mid --into imp/dorian_rt --json` → `"warnings": []`; the imported key is D major.
- Expected: the signature of the mode's parent scale (D dorian → 0 sharps/flats, written as the relative minor or major), plus a way to recover the mode on re-import.
- Actual: `minor` is true only for minor/aeolian/harmonic/melodic minor. Every other mode (dorian, phrygian, lydian, mixolydian, locrian) is written as `majorSf(tonic)`, the tonic's major signature.
- Location: src/midi/smf.cpp:306-313 (addKey)
- Fix: compute the signature from the mode's parent major (dorian: tonic-2, phrygian: tonic-4, lydian: tonic-5, mixolydian: tonic-7, locrian: tonic-11 semitones), with the mi flag 1 for minor-type modes (dorian, phrygian, locrian) using the relative-minor spelling. Also write an FF 01 text `mg:key D dorian` that the importer reads back (and lists as kept, not dropped).
- Acceptance test: `core.smf_modal_key_signature`: D dorian exports `FF 59 00 01`-equivalent (0 accidentals). Export → import keeps `D dorian`. Fails now (`02 00`, imported D major).
- Dedup: new (MG-648 only lists it in the bundle report: tests/core_standalone/r6_export_drop_report_check.cpp:124 "D dorian written as a minor/major signature")

### F3-04 [major] Same-key overlap rewrites and key approximations are silent in every MIDI export except the legacy bundle
- Impact: a user who exports with `midigenesis_ws export`, `midigenesis generate --out`, `midigenesis midi-export` (the DAW/"production MIDI" export), `midigenesis mgl compile`, album export or the MCP export gets note ends moved and key signatures approximated with no message. The dorian test song had 254 rewritten notes. docs/guides/daw-compatibility.md says "The rewrite is reported, not silent", and MG-648 (passed) says "no export silently drops".
- Reproduction (run): `midigenesis_ws import edge/overlap_same_pitch.mid --into imp/overlap_same_pitch` (notes 60 at 0-480 and 240-720), then `midigenesis_ws export imp/overlap_same_pitch --out rt/overlap_same_pitch.mid` → output `exported version #2 ... as mid (… bytes)` and nothing else; the file has note-off at 239 instead of 480. In contrast `midigenesis export leg/dorian.mgproj --dir leg/bundle1 --no-audio` prints 254 `midi_rewritten:` lines and `export_drop: key_change=4`, while `midigenesis generate ... --out leg/dorian.mid` (same song) and `midigenesis midi-export leg/dorian.mgproj --dir leg/mx` print none.
- Expected: every MIDI writer passes an `SmfExportReport` and shows its count (CLI: one summary line plus `--json` items; MCP: a `rewrites` field; studio: the export summary).
- Actual: they call `compositionToSmf(c)` with the default `report = nullptr`.
- Location: src/cli_ws/ws_cli.cpp:399; src/cli/main.cpp:183, 715, 763; src/cli/mgl_cli.cpp:310; src/export/production_midi.cpp:363; src/composer/album.cpp:855; src/mcp/export_tools.cpp:78; src/mcp/song_workspace_tools.cpp:171; include/midigenesis/midi/smf.h:87
- Fix: make the report argument mandatory (no default) so every caller has to decide. Print `midi_rewritten: N notes, key approximated: M (see --json)` in the CLIs and add `rewrites`/`keyApprox` arrays to the `--json` and MCP results. Optionally offer `--no-rewrite` (export V1 with same-key overlaps kept).
- Acceptance test: `cli.ws_export_reports_rewrites`: `midigenesis_ws export` of a workspace with one same-pitch overlap prints `midi_rewritten: 1`, and its `--json` holds one rewrite item. The same check for `generate --out` and `midi-export`. Fails now (no line).
- Dedup: new (a gap in MG-648's "every export" scope; MG-648 covers the bundle only)

### F3-05 [major] Bank select is written after the program change, so the bank is lost on export; a CC before the program at tick 0 also breaks role detection
- Impact: a file from a DAW or GS/XG/GM2 synth that sets bank select (CC0/CC32) and then the program at tick 0 plays the wrong patch after import and re-export, because the bank now follows the program. The importer also keeps program 0 as the track program, so the track's role becomes "piano" and an extra `program 0` is written first.
- Reproduction (run): `edge/bank_then_program.mid` track "Bass": `B0 00 00, B0 20 00, C0 21` at tick 0 → `midigenesis_ws import` (no warning) → `export` → `rt/bank_then_program.mid` track events at tick 0: `C0 00, C0 21, B0 00 00, B0 20 00`. The program comes first, the bank second, and an extra program 0 was added.
- Expected: same-tick order kept as written: bank select MSB/LSB, then program. The program is recognised as the track program, so role = bass.
- Actual: `eventOrderRank` puts program (3) before CC (4). The importer sets `tr.program` only if no control came first at tick 0.
- Location: src/midi/smf.cpp:151-153 (rank), src/midi/smf.cpp:465 (`tr.controls.empty()`), src/midi/smf.cpp:326 (extra initial PC)
- Fix: rank CC0/CC32 before program change (or keep insertion order for same-tick channel messages). In the importer take the first tick-0 program as `tr.program` even after CCs. Keep bank select as a track bank field, which FluidSynth's `bankSelect` uses instead of the hard-coded 0 (src/export/fluidsynth.cpp:201).
- Acceptance test: `core.smf_bank_select_order`: bank_then_program.mid round-trips to `B0 00 00, B0 20 00, C0 21` with no extra `C0 00`, and the imported role is Bass. Fails now.
- Dedup: new

### F3-06 [minor] A JSON export cannot be imported again; the error talks about an MGL plan
- Impact: a user exports `--format json` (documented as a version copy) and expects `import` to read it. They get a cryptic plan error and exit 5.
- Reproduction (run): `midigenesis_ws export ws1 --branch parallel/batch-7 --out song.json --format json` → ok; `midigenesis_ws import song.json --into imp/x5` → `error: ws.import.plan: the plan has errors and was not imported: mgl.schema.missing_version: missing 'mgl_version'` (exit 5).
- Expected: either import detects the score JSON (it has `tracks`/`chords`, no `mgl_version`) and imports it, or it says "this is a MidiGenesis score JSON export; import it as .mgproj or use --format ..." 
- Actual: every `.json` is treated as an MGL plan.
- Location: src/workspace/legacy_import.cpp:176-190 (Mgl branch); src/cli_ws/ws_cli.cpp:395-396 (json export)
- Fix: sniff the JSON: no `mgl_version` plus a `tracks` array → read it as a score (same as the v1 project body) or refuse with code `ws.import.score_json` and that hint.
- Acceptance test: `cli.ws_import_score_json`: export json → import → same score hash (or the explicit hint, exit 2). Fails now (`mgl.schema.missing_version`).
- Dedup: new

### F3-07 [minor] The studio window cannot import a MIDI file
- Impact: a first-time user with their own .mid cannot bring it into the studio window. File > Open only lists `*.mgproj`, there is no Import MIDI action and no drag-and-drop. The only route is `midigenesis_ws import` on the command line, which the window never mentions.
- Reproduction (trace): src/gui/mainwindow.cpp:650 `getOpenFileName(..., tr("MidiGenesis projects (*.mgproj)"))`; the File menu actions (mainwindow.cpp:648-716) have no MIDI import; no `dropEvent` in src/gui.
- Expected: File > Import MIDI... (into a new workspace, through the same legacy_import path with its warnings and dropped list shown).
- Actual: not available.
- Location: src/gui/mainwindow.cpp:648-716
- Fix: add `actionImportMidi` that calls the shared `legacy_import` for a .mid/.midi into a new workspace folder and shows `warnings`/`dropped` in a dialog.
- Acceptance test: studio test `importMidiCreatesWorkspaceAndShowsDrops` (offscreen): import `edge/sysex.mid` → a new workspace opens and the dialog lists "1 SysEx message(s) not preserved". Fails now (no action).
- Dedup: new

### F3-08 [minor] Legacy CLI commands that read a .mid drop SysEx, lyrics and unmatched note-offs without any warning
- Impact: `midigenesis analyze|render|export|midi-export|av|adherence file.mid` silently work on a reduced song. Only `validate` prints the import warnings.
- Reproduction (run): `midigenesis validate edge/markers_lyrics.mid` → `warning [import.meta_unsupported] ...` ×2; `midigenesis render edge/markers_lyrics.mid --out x.wav` / `analyze` → no warning.
- Expected: the same import warnings on stderr (and in JSON outputs) for every command that loads a .mid.
- Actual: `loadAny` builds an `ImportReport` and discards it.
- Location: src/cli/main.cpp:92-99 (loadAny), src/cli/adherence_cli.cpp:37
- Fix: return the report from loadAny and print `warning [code] message` lines on stderr (one summary line per code).
- Acceptance test: `cli.render_import_warnings`: render of markers_lyrics.mid prints `import.meta_unsupported` on stderr. Fails now.
- Dedup: new

### F3-09 [minor] Implausible SMF values are accepted silently (absurd tempo, zero/invalid meter, 139,811-bar song)
- Impact: a damaged or odd file imports "fine" but the workspace holds a 60,000,000 BPM tempo, a 1/1 meter instead of 0/x, a 5/64 meter instead of 5/512, or a 268-million-tick song that MGL (1..1024 bars) and render (1800 s) later refuse with unrelated errors.
- Reproduction (run): `midigenesis_ws import edge/notempo_tiny_tempo.mid` (FF 51 00 00 01) → ok, no warning, re-export tempo 60000000.0 BPM; `edge/meter_den0.mid` (FF 58 00 00) → 1/1 silently; `edge/meter_huge_den.mid` (den exponent 9) → 5/64 silently; `edge/huge_delta_rest.mid` → ok, then `midigenesis mgl decompile` → `error mgl.sem.range: section length 139811 bars is out of range` and `midigenesis render edge/huge_delta.mid` → `error: render exceeds maximum duration`.
- Expected: warnings (`import.tempo_out_of_range`, `import.bad_meter`) with the clamped value, and a clear refusal or warning when the song is longer than the product's limits.
- Actual: values clamped or kept with no warning. The SMF reader's `maxTick` is 2^40.
- Location: src/midi/smf.cpp:388-394, include/midigenesis/midi/smf.h:38
- Fix: warn and clamp tempo to 10..400 BPM (or a documented range). Warn on numerator 0 or denominator exponent > 6. Warn `import.too_long` when the end exceeds 1024 bars or 1800 s.
- Acceptance test: `core.smf_import_implausible_values`: each of the four edge files yields its named warning. Fails now (no warning).
- Dedup: new

### F3-10 [minor] `midigenesis render` overwrites an existing file without asking and writes WAV bytes into any extension; `ws export --format mid` writes MIDI into a .json name
- Impact: a user who types `--out mix.mp3` gets a WAV named .mp3. A repeated render silently replaces an earlier one, while `midigenesis_ws export` refuses to overwrite (exit 7) and `midi-export` refuses too (exit 3). The behaviour differs by tool.
- Reproduction (run): `midigenesis render edge/fmt1.mid --out leg/fmt1.wav` twice → both exit 0, the file is replaced; `midigenesis render edge/fmt1.mid --out leg/x.mp3` → exit 0, file starts with `RIFF`; `midigenesis_ws export ws1 --branch parallel/batch-7 --out song4.json --format mid` → exit 0, file starts with `MThd`.
- Expected: refuse an existing target unless `--overwrite`. Refuse or warn when the extension does not match the written format.
- Actual: as above.
- Location: src/cli/main.cpp:326-334; src/cli_ws/ws_cli.cpp:366-372
- Fix: add the ws-style `exists` check and `--overwrite` to render. Refuse `--out` without a `.wav` extension (`render writes WAV; use a .wav name`). In ws export, warn when `--format` contradicts the extension.
- Acceptance test: `cli.render_refuses_existing`: a second render without `--overwrite` exits 7 (or the current exit table's refused code) and leaves the file unchanged. `cli.render_wrong_extension` exits 2. Both fail now.
- Dedup: new

### F3-11 [minor] SoundFont approval can survive a file change (fingerprint cache keyed on size + mtime); its test is flaky
- Impact: if a SoundFont is replaced by a different file of the same size and timestamp (copy tools that keep timestamps), the old approval still applies. The gate test `test_fluidsynth_loader` fails intermittently (1 of 4 runs here), which can redden a batch gate for no product change.
- Reproduction (run): `mg_qt_tests.exe test_fluidsynth_loader -o leg/tf.txt,txt` → `FAIL! approvedSoundFontSelectsSampledBackend() Actual "fluidsynth.ok" Expected "soundfont.unapproved"` at tests/qt/test_fluidsynth_loader.cpp(227). Three re-runs of that function passed. The test rewrites the file with an equal-length payload ("payload" → "changed") within the same millisecond.
- Expected: a changed file is never treated as approved.
- Actual: `fingerprint()` returns the cached SHA-256 when path|size|mtime match.
- Location: src/qt/fluidsynth_loader.cpp:170-181
- Fix: hash on every resolve (SoundFonts are read anyway when loaded), or add the file ID/change time and a cheap head+tail sample hash to the cache key. Make the test change the size, or touch the mtime, to remove the flake either way.
- Acceptance test: `test_fluidsynth_loader approvedSoundFontSelectsSampledBackend` run 50 times in a loop passes every time. A new case swaps a same-size file with the mtime restored and expects `soundfont.unapproved`. Fails now intermittently.
- Dedup: new

### F3-12 [minor] A missing End Of Track refuses the whole file although every note is intact
- Impact: files from some older sequencers or hand tools that omit FF 2F cannot be imported at all; many readers accept them.
- Reproduction (run): `midigenesis_ws import edge/no_eot.mid --into imp/no_eot` → `error: ws.import.read: midi.missing_eot: track 0 lacks End Of Track` (exit 3).
- Expected: import with a warning `import.missing_eot` (end = last event) when the chunk length is consistent.
- Actual: hard refusal (tested as intended in test_midi malformedFixtures).
- Location: src/midi/smf.cpp:137
- Fix: when the track chunk is fully consumed without FF 2F, accept it and add a warning. Keep the refusal for a truncated chunk.
- Acceptance test: `core.smf_missing_eot_tolerated`: no_eot.mid imports 3 notes with `import.missing_eot`. Fails now (change the existing malformedFixtures case accordingly).
- Dedup: new

### F3-13 [polish] Import and render error messages are developer jargon without the numbers a user needs
- Impact: users see `missing MThd chunk`, `cannot stat 'x.mid'`, `track 0 lacks End Of Track`, `data byte without running status`, `track count exceeds limit` (no limit or count), `render exceeds maximum duration` (no 1800 s or actual length). They cannot tell whether the file is broken or just too big.
- Reproduction (run): `midigenesis_ws import edge/garbage.mid ...` → `midi.bad_header: missing MThd chunk`; `import edge/tracks1000.mid` → `midi.too_many_tracks: track count exceeds limit`; `import nothere.mid` → `io.not_found: cannot stat 'nothere.mid': ...`; `midigenesis render edge/huge_delta.mid` → `error: render exceeds maximum duration`.
- Expected: e.g. "this is not a MIDI file (it does not start with MThd)", "the file has 1000 tracks; at most 256 are supported", "file not found: nothere.mid", "the song is 155 h long; render supports up to 30 min".
- Actual: as above.
- Location: src/midi/smf.cpp:55-137, src/midi/smf.cpp:510, src/export/audio.cpp:60, src/export/fluidsynth.cpp:182
- Fix: keep the codes, rewrite the messages in plain words and include limit and actual values.
- Acceptance test: `core.smf_error_messages_plain`: the too_many_tracks message contains "1000" and "256"; the audio.too_long message contains "1800". Fails now.
- Dedup: new

### F3-14 [polish] Imported MIDI songs are titled "Untitled" even when the file has a name
- Impact: a format-0 file's track name ("fmt0 song") becomes the track label `fmt0 song ch1` and the song is "Untitled". A file without a name also ignores its file stem. Library and album lists fill up with "Untitled".
- Reproduction (run): `midigenesis_ws import edge/fmt0.mid --into imp/fmt0` then `midigenesis_ws info imp/fmt0` → `title     Untitled`; `import edge/notempo.mid` → `Untitled`. (MGL imports use the stem: legacy_import.cpp:189.)
- Expected: title = format-0 track name, else the format-1 conductor name, else the file stem (as for MGL).
- Actual: "Untitled".
- Location: src/midi/smf.cpp:401; src/workspace/legacy_import.cpp:162-172
- Fix: in the Midi branch set `r.title` from `score.title`, else the format-0 track name, else `stemOf(path)`.
- Acceptance test: `core.ws_import_midi_title`: fmt0.mid → title "fmt0 song"; notempo.mid → "notempo". Fails now.
- Dedup: new

### F3-15 [polish] Export folder and conflict behaviour differ between the export commands
- Impact: `midigenesis export --dir` creates a missing folder, while `midi-export --dir` refuses with `production.no_parent` (exit 3). An existing destination is exit 3 in `midi-export` and exit 7 in `midigenesis_ws`. The bundle export floods stdout with one `midi_rewritten:` line per note (254 lines for one song).
- Reproduction (run): `midigenesis midi-export edge/huge_delta_rest.mid --dir leg/hx` → `error: [production.no_parent] destination directory does not exist` (exit 3); a second `midi-export ... --dir leg/mx` → `production.exists` exit 3; `midigenesis export leg/dorian.mgproj --dir leg/bundle1 --no-audio` → 254 `midi_rewritten:` lines.
- Expected: one rule (create the folder, or refuse in both) and one exit code for "exists" (7 per the current exit table). The bundle prints a count with the items in export_report.json.
- Actual: as above.
- Location: src/cli/main.cpp:337-348; src/export/production_midi.cpp (destination checks)
- Fix: align on create-if-missing and exit 7 for "exists". Print `midi_rewritten: N (see export_report.json)` unless `--verbose`.
- Acceptance test: `cli.midi_export_creates_dir` and `cli.midi_export_exists_exit7`. Fail now.
- Dedup: new

## Leads

### L3-01 `midigenesis analyze` scores a one-note imported file 1.0 with the hard gate passed
- Suspicion: `analyze edge/huge_delta.mid` (one note) and `edge/notempo_tiny_tempo.mid` report `"composite": {"profile": "progressive_trance", "score": 1.0, "coverage": 0.17}, "hardGatePassed": true`. A user may read that as "perfect".
- Why not verified: this belongs to the analysis/metrics area (scoring semantics); I did not trace the composite.
- What would verify it: area owning analysis runs analyze on a 1-note file and checks whether a low coverage should cap the score or hide it.

### L3-02 FluidSynth: tracks that share a MIDI channel play with the last track's program
- Suspicion: src/export/fluidsynth.cpp:200-202 sends each track's start program on its channel. Imported files with more than 16 tracks (or two tracks on one channel) all sound with the last program sent.
- Why not verified: no SoundFont on the host (none downloaded, per the brief).
- What would verify it: the opt-in `real_fluidsynth.render` test with a two-tracks-one-channel fixture, comparing per-track spectra, or the fake library recording program calls per channel.

### L3-03 SoundFont paths with non-ASCII characters
- Suspicion: `cfg_.soundFontPath` (UTF-8 from `QDir::toNativeSeparators(...).toStdString()`) is passed to `fluid_sfload`, which on Windows may use the ANSI code page. The guide lists this as a limitation, but the studio does not warn when such a path is chosen.
- Why not verified: needs a real FluidSynth and SoundFont.
- What would verify it: an opt-in real test with `C:/tmp/Sóund/x.sf2`. If it fails, the instrument preview should show a specific reason instead of `soundfont.load_failed`.

### L3-04 Overlapping same-pitch notes are paired first-in-first-out on import
- Suspicion: `on60@0, on60@240, off@480, off@720` becomes notes 0-480 and 240-720 (FIFO). DAWs differ: REAPER pairs LIFO or ends the first at the second on. After export F3-04 rewrites it silently, so the round trip changes durations.
- Why not verified: no DAW run in this audit.
- What would verify it: compare with the REAPER import script (scripts/daw/run_reaper_import.ps1) on `edge/overlap_same_pitch.mid`.

### L3-05 `midigenesis --help` prints the usage and exits 2
- Suspicion: asking for help is not a usage error. Scripts that check `--help` see a failure (main.cpp:89 `return 2`).
- Why not verified: belongs to the CLI area. Recorded here only as an observation.
- What would verify it: area 1 decides whether `--help` should exit 0.

## Environment notes
- No SoundFont exists on the host, and none was downloaded. FluidSynth render was audited from code (src/export/fluidsynth.cpp, src/qt/fluidsynth_loader.cpp) and with the mock/fake-library tests: `mg_qt_tests test_fluidsynth_backend`, `test_fluidsynth_loader` (1 intermittent failure, F3-11), `test_midi` (12/12), `test_export`, `test_production_midi` all ran. The CLI never uses FluidSynth (documented in instrument-preview.md "The CLI is core-only and always uses the oscillator"). With no SoundFont the studio shows "No SoundFont configured. MidiGenesis never downloads or bundles SoundFonts." (src/gui/instrument_preview.cpp:187) and falls back to the oscillator with a reason. That is clear, so it is not a finding.
- `mg_qt_tests.exe <name>` writes nothing to the console in this environment. Use `-o file,txt` to see results.
- What passed cleanly: format 0/1, running status, velocity-0 note-off, SMPTE (clear refusal), format 2 (clear refusal), empty, garbage, truncated, header only, meta overrun, unknown chunk (skipped), SysEx (reported), lyrics/text (reported), zero-length (warned, 1 tick), dangling note-on (reported), 3/4 and 7/8 and tempo changes (kept), drums on channel 10, 64 tracks, mid-bar meter (warned and moved). A mid → import → mid round trip of a composed 160-bar song keeps notes (6999), channels, programs, names, tempo, meter and key exactly; only the markers are lost (F3-01). mgproj round trip is exact. No crash and no hang on any input; the slowest import took 1.1 s.
- The studio window was not launched (only code traces), and MCP export was traced, not run.
