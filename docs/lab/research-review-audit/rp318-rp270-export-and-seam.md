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
