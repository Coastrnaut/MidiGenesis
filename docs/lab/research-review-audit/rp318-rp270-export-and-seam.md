# What does a MIDI export lose, and does a filled gap fit both sides? (RP-318, RP-270)

Protocol written 2026-12-22, 18:56 EST, before any of the songs below was exported. Until then only one made-up song
(`try/made.mgl`) had been used. Everything here is exploratory. Nothing was listened to and no song is called better than
another. Results are added below the protocol; the protocol is not changed after a result.

## Protocol

### Questions

- **RP-318.** E07 compared an export only with its own re-import, read by the program itself. Here: does the exported file,
  read by my own reader, say what the song says? Is every difference named by the program?
- **RP-270.** Do the new notes in a gap depend on the music after the gap? Do they fit it?

### Inputs

- Songs: 24 committed plans (`tests/fixtures/r6/main/*.mgl`) and the 4 album plans (`tests/fixtures/album`), seed 1. The
  list of 28 file hashes has sha256 `93a0ea65…7155c235d`. A look at their songs before this page showed what they do *not*
  use: no tempo or metre change, no key change, no controller, no articulation, no shared channel.
- So 20 made-up songs carry those features (`made24.py`): tempo changes; metre changes; 24 keys; all 23 scales; controllers;
  controllers out of range; note marks (articulation, lock, release force); same-key overlaps; extremes of key, force and
  length; names in other scripts, long and empty; equal names; muted, solo, locked, empty parts; 18 parts on 16 channels;
  96, 1000 and 32764 ticks a quarter; two tuned songs; no key or tempo declared; odd sections.
- Programs: the read-only drop `build-proto-37b6567bed`, copied and checked against its sums. `midigenesis.exe` 728a4267…087f81b6,
  `midigenesis_ws.exe` 84758f11…230f236e2c.
- Scripts, in `C:/GIT/MidiGenesis-tmp/research-r/runs-24/` (sha256, first 16 digits): `common.py` 3374b0658fffb5a2, `mid24.py`
  (reader and comparison) 9773a825fe585d65, `made24.py` 7c7ce5497ebe05a3, `a_export.py` f857e59465d457c5, `a_judge.py`
  42f8965a1b7075d7, `b_damage.py` 600319ac650875cb, `c_seam.py` 2f72fcb9fc4675f6, `d_table.py` 271143169233d03e.
- Every command line is kept in `commands.jsonl` there. No model, no network, no audio.

### RP-318: seven ways out, one comparison

| Way | Command | What the program says about it |
|---|---|---|
| compile | `mgl compile PLAN --out F.mid --project F.mgproj` (plans only) | printed lines |
| export | `export F.mgproj --dir D --no-audio`; also its files per part, and `--format-0` | printed lines and `export_report.json` |
| planned | `export F.mgproj --out F.mid` | printed lines |
| production | `midi-export F.mgproj --dir D`; also its stems | printed lines and the checklist |
| ws export | `midigenesis_ws import`, then `export --format mid` | printed lines |
| studio export | `studio export --format mid --export-report` | report file |

"The song" is the project file as saved by the program (plans) or as written by me (made-up). It is read as plain JSON.

**Compared:** each note's start, end, key, force and release force; tempo and metre at each tick; key; title; part names;
part sounds; channel; every controller, bend and pressure event and the order inside one tick; section markers; ticks a
quarter; the end of the song. A tuned song is checked for how many cents each note sounds from its place.

**Two methods.** A pairs the notes and lists what changed in each. B pairs nothing: it counts key presses and releases by
tick, key and force. What A lists must explain B exactly. A disagreement is reported and voids that part.

**Named or silent.** A difference is *named* if the program gives the note's number and the value that I find in the file,
or the new channel of a part. All else is *silent*. The other way round, each line of the program must be true in the file.
Keys that a key signature cannot hold are counted apart: named or not.

**Fields with no place in MIDI** (articulation, lock, motif, mute, solo, role, engine, chords, section type, energy): I count
the songs that have them and whether the program's words mention them.

**One device.** All parts of a file are also played together, as one sound module on one port would: how many notes get the
sound of another part, and how many keys of two parts clash on one channel?

*Pass, per song and way:* no silent difference. *The answer can be* pass, a list of silent losses, or "refused".

### RP-270: the fixture of rp270-seam-infill.md

One hand-made song of 16 bars in C major, Lead and Bass. The Lead's bars 7-8 are written again by `studio part alternatives
--start-bar 6 --end-bar 8`. Side X has a C chord and C5 in bar 9, side Y a G chord and G4; bars 10-16 and all to the left are
the same. Seeds 1 to 20.

| Arm | Options | Expected from the code |
|---|---|---|
| A1 | `--engine contour_arch` | X and Y give the same notes |
| A2 | the same with `--context` | the same notes |
| A3 | the same with `--context --context-section 2` | the same notes |
| A4 | `--engine tr_motif_pickup` | different, last note beside the arrival root |
| A4b (added) | `--engine tr_pivot_bridge` | different |

A5 (form-aware) **cannot run**: no command, tool or window sets that option (`formAware`, `include/midigenesis/generators/edit.h:72`);
the missing command is a `--form-aware` switch on `part alternatives`. The code for A1 to A4 is the same as in the desk study.

*Check 1:* number of seeds whose gap notes differ between X and Y. A4 and A4b are repeated with only the chord of bar 9
changed and with only its notes changed. *Check 2,* from the MIDI file alone: is the last Lead note before bar 9 a scale step
beside the arrival root (B or D for X, F or A for Y)? Each gap is scored against its own side and against the other side.
The verdict per arm follows the table of the desk study. Refused seeds are listed, never replaced.

### Planted failures

- 16 kinds of damage, one at a time, in the file of each song (a note louder, moved one tick, longer, lost, doubled, other
  release, sound, bend, channel, tempo, metre, key, marker changed, marker lost, name, title). The check must find that one
  place and nothing else.
- In the report: one true line removed (its difference must turn silent); one line made false (must be noticed).
- RP-270: a gap ending on B must fit X only, one ending on A must fit Y only; one changed loudness must be found.

A check whose planted failure is missed is void for that kind.

### Runs and count

Everything runs twice in separate folders; the results and file hashes must be equal. Counts with n, exact 95% intervals
(Clopper-Pearson) where a rate over songs or seeds makes sense. The songs are not a random sample, and engines repeat exactly,
so an interval describes this set only.

### Changes from the older protocols

- E07 used 50 items; its 26 engine fixtures and the scores are not used here. MusicXML is not compared: the item's "every
  export" is therefore answered for MIDI only.
- The desk study named 5 arms; A5 cannot run, A4b is added.
- While the seam script was being tried, two seeds (1 and 2) were refused because my fixture stored a setting the program does
  not know. The fixture was corrected and the trial repeated with seeds 101 and 102. No result of seeds 1 to 20 was seen.
- Known before the run from reading the code: same-key overlaps are shortened and named; a drum part with sound 0 gets no
  sound event; controller values are cut to 7 bits; two parts may share a channel.

## Results (2026-12-22, 19:15 EST)
Both runs are equal: 48 songs on all their ways out and 280 gaps, same results and file hashes. Methods A and B agreed in
every part of every file. **Planted failures:** all 16 kinds of damage were found and nothing else, in 28 of 28 plan songs and 18 of
18 made-up songs (17 for tempo and key: one song declares none; the two tuned songs were left out). Report lines: 8 of 8. The
damage script first stopped at the song without a tempo; one guard was added (now 07eaedce73a63c1e), no rule changed.

### RP-318, the 28 plan songs (36,295 notes)
All six ways gave the same bytes for each song, so there is one result.

| What | Result |
|---|---|
| Notes | none lost, none added, no start, key, force or release changed. 32 notes end earlier (3 songs: 02_long_watch 16, main-15 11, main-13 5) because the same key starts again. **All 32 named, on every way, with the right values** |
| Tempo, metre, title, part names, channels, markers, end | equal in 28 of 28 (0.877 to 1) |
| Key | equal; the 2 modal keys (main-06, main-11) are kept as text and named |
| Part sounds | equal, but on 21 songs the drum part has sound 0 and the file has no sound event for it. **Silent** |
| Lines of the program about notes | 192 (32 on each way), all true |

By the strict rule 7 of 28 songs pass (0.107 to 0.449); the drum sound is the only reason. Without it 28 of 28 pass. It matters only
on a device that was set to another drum kit before. The files per part say the same as the whole file, but their title is the part's
name. The one-track file (`--format-0`) loses the part names and prints nothing about it.

### RP-318, the 20 made-up songs
| Song | Difference between song and file | Named? |
|---|---|---|
| Same-key overlaps | 12 starts or ends moved; one more end moved by 2 ticks | 12 yes; the last no (the line gives the new start only) |
| All scales | 20 keys kept as text. For 6 of the 24 keys (pentatonic minor, twice, blues, Hungarian minor, one octatonic, hirajoshi) the signature is the *major* one of the tonic, though the scale has a minor third | yes, in these words |
| Controllers out of range | volume 200 becomes 72, controller 130 becomes 2, sound 200 becomes 72, pressure 300 becomes 44, bend 9000 becomes 8191 | **silent** |
| Muted part | is in the file and plays | **silent** (the file cannot say "muted") |
| 18 parts on 16 channels | played on one device, 64 of 576 notes get another part's sound; 128 key clashes | silent on export, production and both workspace ways; `export --out` refuses and says why |
| Tuned, too many parts | 144 notes out of tune | yes, exactly 144 |
| Tempo change after the last note; empty part name | the file lasts 84,639 ticks longer; the name becomes the role, "bass" | silent |
| No key or tempo declared | not written; readers take the same values | silent, no loss |
| Tempo, metre, 24 keys, controllers in range, note force and release, extremes, other scripts and long names, equal names, 96, 1000 and 32764 ticks, tuned, odd sections | none | - |

A production export also adds a "bend to the middle" at the end of a part that ends bent. Leaving out that and the drum sound, 14 of
20 songs had no silent difference (a muted part or a shared channel is none: the file says what the song says).

*Two wrong marks by my own scripts.* A line was called false because it says a one-tick note "ends at 7681 instead of 7681"; it
is true, only empty. The tuning check counted 355 notes: it took a bend at the very tick where a note ends as part of that note.
Corrected (not planned), it gives 144 of 384, as the program says.

**Fields with no place in MIDI.** Chords, role, engine, motif marks and section type, length, energy and tension were present in all
28 plan songs. No way says that they are missing (the word search found only unrelated words, such as a part called CHORDS). For
articulation the export report counts 20 of 20 marks as lost and the checklist says that none are written; the other three
ways say nothing. Mute, solo, group and note lock: nothing on any way.

### RP-270
| Arm (n = 20 seeds each, none refused) | X and Y differ | Only the chord changed | Only the notes changed | Last note beside own root / other root, of 40 |
|---|---|---|---|---|
| A1 default | 0 (0 to 0.168) | - | - | 20 / 20 |
| A2 context | 0 (0 to 0.168) | - | - | 0 / 0 |
| A3 context, section 2 | 0 (0 to 0.168) | - | - | 0 / 0 |
| A4 motif pickup | 20 (0.832 to 1) | 20 | 0 | 40 / 0 |
| A4b pivot bridge | 18 (0.683 to 0.988) | 18 | 0 | 0 / 18 |

Outside the gap nothing changed in 280 of 280; the file had the same gap notes as the song. The plants were found.
- **A1, A2, A3: no dependence on the right side was found.** The gap was the same whatever came next. All 20 takes of A1 ended on B;
  with context on C, a tone of the F chord *inside* the gap.
- **A4: conditioned on the arrival chord**, for this arm and fixture; the notes after the gap have no influence.
- **A4b:** by the rule fixed before the run, it depends on the right side but not in a way that fits the join. This engine does not aim
  at a step beside the root. *Not planned:* its last note was a tone of its own arrival chord in 40 of 40 gaps, of the other in 7.
- A5 did not run. Its missing command is pending as MG-3868.
- **C17-R3 stays as worded.** A sentence that MidiGenesis writes seams from both sides would be wrong for the default and for
  `--context`. This is one hand-made song, one key, one part, one gap length.

### Not planned: more looks
Scripts `x_ways.py` 82b612af14bd6f4f, `x_repeat.py` d83cf41064d6e322 (twice, equal), `x_tuning.py` 1d233639eba36d6a, `x_seam.py`
7f9d0213c0590f2b (once).
- The workspace had refused 6 made-up songs. In 5 the fault was mine (double numbers, an empty section); corrected, both workspace
  ways gave the results above. The sixth has controllers out of range and was rightly refused.
- A plan with 18 parts does not compile without the line `CHANNELS REPEAT`. With it, the compile warns that a single synthesizer
  would mix the sounds. A later `export` or `midi-export` of the same song prints no such warning (350 key clashes).

### Product findings
| Finding | Where (build 37b6567bed) | Basis |
|---|---|---|
| `export` (both forms) and `midi-export` accept a song with controller values out of range and write other values, silently. The workspace refuses the same song (`score.invalid_control`) | `src/midi/smf.cpp:625-633` cuts to 7 bits; `src/cli/main.cpp:1353` loads without the check of `src/core/validate.cpp:120-132` | two runs, and code |
| Minor pentatonic, blues, Hungarian minor and others get the major signature of the tonic; a plan in `KEY A_MINOR_PENTATONIC` or `KEY A_BLUES` gives three sharps | `src/midi/smf.cpp:383` | two runs, and code |
| A muted part is exported and no way mentions it (with `--exclude-muted` it is left out and named) | `src/export/package.cpp:1502` | two runs, and code |
| Shared channels: `export` and `midi-export` do not repeat the compile's warning | command: `export S.mgproj --dir D --no-audio` | two runs |
| The context option collects the chord and the notes after the gap and does not use them | `src/generators/region_context.cpp:90-103`, `112-168` | 40 of 40 seeds in two arms, and code |

**Not checked:** MusicXML and E07's own 905 report items (RP-318 stays open for both); variations, `--song-marks` (said to write
chords and roles), articulation maps, controller lanes; the window; how a DAW reads the files; other seeds; other engines.

### Sentences in the paper
Nothing is contradicted (the papers describe older builds). `docs/lab/paper/manuscript.md:1099` (`technical-report.md:1507` in like
words): "The first export was not compared with the composition itself." Proposed addition: "On a later build, an independent reader
compared 28 other songs (36,295 notes) with their MIDI files: no note was lost and all 32 shortened notes were named (exploratory)."

# Proposed addition to rp318-rp490-musicxml-and-schemas.md (or a new results section of RP-318)

### Every export format, each difference by two methods (2026-12-24, 18:30 EST, build c3c9a59fe9)

Protocol written at 17:57 EST before any song was exported on this build (`C:/GIT/MidiGenesis-tmp/research-r/R184/protocol.md`).
Exploratory. Nothing was listened to. Same 82 songs as above: 50 E07 plans (seed 20261203), 4 album plans (seed 1), 28 made-up
songs. Read-only drop `build-proto-c3c9a59fe9`, `midigenesis.exe` 89ef76ab…, checked against its sums. Per song: a plain
`export --no-audio` and one with `--format-0 --chord-symbols --song-marks --text-notation`. That gives 11 outputs: whole MIDI,
format-0 MIDI, MIDI per part, MIDI with song marks, MusicXML, ABC, LilyPond, composition.json, chord_progression.json and
musical_structure.json. **Two methods for notes.** Method 1 is my own reader with the notes paired to the song's. Method 2 is a
second reader counting starts and ends by tick and key, with no pairing. The second reader is the program's `events` for MIDI,
the program's own MusicXML reader (`export score.musicxml --out`, then `events`) for scores, and the LilyPond file for the ABC
file (both are written from the same notes). **Two methods for other fields.** Method 1 is the parsed reader; method 2 is a
plain text or byte search. Everything ran twice with equal results. Scripts and the table, `drops.tsv` (1,568 rows, sha256
6527e518…), are in `C:/GIT/MidiGenesis-tmp/research-r/R184/` (`r_judge.py` ff750b14…, `textnote.py` 5621d196…, `r_plant.py`
ace25de7…).

**Agreement.** 1,541 of 1,568 rows agree. 1 row is open: `events` refuses a per-part file whose name has characters outside the
Windows code page, and the export itself wrote that name. The other 26 rows come from MusicXML notes in 10 songs with offset
starts. The program's reader moves the end of the note with `attack`. The standard (my reader) moves only the start. Both find
a changed length in the same notes, but by different amounts (equal counts of changed notes in 6 of the 10 songs), so those 10
songs are open for lengths. **Planted failures:** found in 81 of 81 for ABC octave, ABC length and MusicXML key signature (found
by both methods), 76 of 76 for LilyPond octave (5 not made) and 80 of 80 for a format-0 key.

**Differences, all confirmed by both methods.**

| Format | Difference | Songs (count) | Named? |
|---|---|---|---|
| MIDI (whole, per part, song marks, format 0; the same notes in all four) | no note lost or added. 35 notes in 4 plans end earlier where the same key starts again; the made-up overlaps song has 5 starts, 3 forces and 9 ends changed. No sound event for drum sound 0 (62 songs). The undeclared song has no tempo, and the empty part name is not written | 66 | not rechecked on this build (named on 37b6567bed); drum sound no |
| MIDI format 0 | part names lost (81 songs, 316) | 81 | no |
| MIDI format 0 | refused when two drum parts share a key on one channel (trap) or the metre has no whole 1/16 (metre) | 2 | yes, reason printed |
| MIDI per part | the title is the part's name (324 files) | 82 | no |
| MIDI song marks | chords and roles are written (3,234 marks); motif marks (41 songs), engine (50) and section type, energy and tension (82) are not | 82 | no |
| MusicXML | as above: section names (82 songs, 314), chord symbols without `--chord-symbols` (48 songs, 2,879; all written with it), church modes and pentatonic scales with the major key signature (7 songs, 19 parts), drawn values (11 songs, 744), marks (x-marks, 19), muted part written | | no |
| ABC and LilyPond | drum parts left out (61 songs, 62 parts); a pitched part on channel 10 is left out as a drum part (many-parts) | 62 | yes, as a count (`drums_left_out`) |
| ABC and LilyPond | lengths moved to a 1/16 grid (38,541 notes in 54 songs, 45 by more than a 1/32), starts moved (296 notes in 10 songs) | 54 | as a count (`moved_to_grid` 39,203 against my 38,837; equal per song in 77 of 81) |
| ABC and LilyPond | key changes not written (4 songs, 54 changes) | 4 | no: `key_changed=0` is printed |
| ABC and LilyPond | section names (81 songs, 312) and chord symbols, even with `--chord-symbols` (48 songs, 2,879), not written | 81 | no |
| ABC and LilyPond | tempos off the bar are moved and rounded (made-up song tempo, 7 of 8) | 1 | no |
| ABC and LilyPond | text notation refused for a metre of 15/32 | 1 | yes |
| musical_structure.json | section tension and lock left out | 82 | no |
| composition.json, chord_progression.json | equal to the song | 82 of 82 | - |

The ABC and LilyPond files get church modes right (`K:D dorian`, `\key d \dorian`), but the MusicXML score does not. No export
report item names a difference in ABC, LilyPond, format 0 or the JSON files: the report's `fidelity` lists only the whole MIDI
file, the per-part files and the score.

*Not planned (changes after the first look):* when the export with all options was refused, the export was repeated once
without `--format-0`, then without `--text-notation`, and the refusal was kept. A score that the program's reader refused for
needing two ports was read with `--ports 4`. Five errors in my own scripts were corrected, and none of the fixes changed a rule:
key-signature parsing of ABC and LilyPond modes, chord symbols looked for in the first part only, a word search for section
names, pairing of notes moved a few ticks, and escaped quotes in a LilyPond title.

**Not checked:** how notation programs or `abc2midi`/LilyPond render these files; the standard schema files; `--plan-marks`,
`--ai-disclosure`, the audio and `av` packages; the studio window; other seeds. **RP-318 acceptance:** every export
difference is now listed for these 82 songs. Each is confirmed by two methods, except the note lengths of 10 MusicXML scores,
where the two readers read the `attack` attribute differently (open), and one per-part file that `events` cannot open (open).

**Product findings (new):** `events` cannot open a file whose name has characters outside the code page, though `export`
writes such names (`made/names`, `tracks/01_Leadstimme ü 主旋律 🎸.mid`, exit 2). The program's MusicXML reader moves a note's
end with `attack`, unlike the standard. Text notation leaves out a pitched part on channel 10 as a drum part, drops key changes
without a word, and leaves out chord symbols even with `--chord-symbols`. Format 0 loses part names without a word.
musical_structure.json has no section tension or lock. No id search was done for these.
