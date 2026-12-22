# Research items, group J: exports, re-imports, archives and portability

Code read: origin/main at f457162322. Everything below is by reading; no program, build or test was run.
One Linux CI log was read for the archive tests (run 51081107150, 2026-12-22 09:22 EST).
One line per item is in `rp-loop-j.tsv`.

| Result | Count | Items |
|---|---|---|
| met | 1 | RP-653 |
| covered by open MG ids | 11 | RP-400, RP-447, RP-520, RP-521, RP-523, RP-548, RP-623, RP-624, RP-632, RP-746, RP-748 |
| duplicate | 2 | RP-546 (of RP-521), RP-547 (of RP-523) |
| needs engineering | 1 | RP-522 |

**Shared answer.** Exports list most of what they lose, by kind and count. Archives written on Windows by earlier builds
open on Linux with the same music. Most "covered" items need more than one MG id and close only when all of them are done.

## Real gaps

1. **Written note values can be wrong in a score** (RP-522, no MG id found). `typeFor` (`src/export/package.cpp:228`)
   picks the largest plain value that fits. A note of 1.25 quarters is written as a plain quarter with a longer
   `<duration>`. Triplets are moved to a 1/32 grid and written without `<time-modification>`. By arithmetic, eighth
   triplets at ticks 0, 160, 320 become 0, 180, 300. The report calls this only "microtiming". The product's own reader
   does not notice, because it reads the duration and the stored onset offset and ignores the written value.
2. **A MIDI export does not say that the song plan is lost** (RP-522, RP-748, no MG id found for the notice).
   `makeExportDropReport` (`src/export/package.cpp:1300-1307`) lists only overlaps and approximated keys. Part roles,
   section type, energy and tension, motifs and chords are lost without an item, so the list can be empty. MG-1534 AC-4
   (pending) names this failure, but the test it was merged into does not plant these fields. The handoff page
   (E64) already covers the role loss itself; only the missing notice is new here.
3. **No outside program has read the current files** (RP-523). The one recorded import is REAPER 7.86 with MIDI export
   version 2 (`tests/daw/evidence/reaper-20261201-v2.json`). Version 3 is current. No notation program has read a score.
   MG-1229 and MG-1916 (pending) own this, and RP-218 holds a ready REAPER protocol.
4. **The archive has no plain description of its tables** (RP-521, RP-746). MG-2461 AC-1 and AC-4 (pending) own this.
5. **A stored version has no model id** (RP-400, RP-520). See `include/midigenesis/workspace/store.h:60-81`.
   MG-2273 AC-4 (pending) owns this.

`--plan-marks` keeps sections and motifs in MIDI, but only `midigenesis export` and `midi-export` have it
(`src/cli/main.cpp:1393`, `:3127`). `studio export` has only `--song-marks`, and the studio window sets neither.
MG-3711 and MG-3923 should cover those paths too.

## Engineering tasks without an MG id

**Task 1, RP-522: note values that match the length.** In `toMusicXml` (`src/export/package.cpp:228`, `:580`, `:593`),
split a note or rest whose length is not a plain or dotted value into tied notes or several rests. Write notes that lie
on a triplet grid as triplets, with `<time-modification>`. List every other onset or length that was rounded.
Test: a song with a 1.25-quarter note, an empty 7/8 bar and one beat of eighth triplets. A separate reader computes the
length from the value, dots and `<time-modification>`, and it must equal `<duration>` for every note and rest.
Planted failure: today's output for that song (a plain quarter with the duration of 1.25 quarters) must fail the test.
Score bytes change, so the fixtures need a new version.

**Task 2, RP-522 and RP-748: say what a MIDI file does not hold.** In `makeExportDropReport`
(`src/export/package.cpp:1296`), add one item with a count for each kind of plan data the file lacks: part roles, section
type, energy and tension, motifs, chords and articulations. Leave an item out when the matching marks were written.
`takeFileEvents` (`src/workspace/archive_check.cpp:310`) already counts most of these for archives; its section row would
need energy and tension. MIDI bytes do not change.
Test: a song with two roles, section energy, one motif and chords gives one item per kind with the right count. With
`--song-marks --plan-marks`, the items for the kept fields disappear.
Planted failure: the same song with an empty list, as today, must fail the test.

## Run protocols (offline, no model calls)

Copy the released programs out first and record their SHA-256. Neither run makes a quality claim.

**Protocol 1, RP-522: how many exported notes have a wrong written value or an unlisted loss?**
- Input: the 24 plans in `tests/fixtures/r6/main/songs`, seed 1, and one planted plan with the three cases of task 1.
  Positions such as `BEAT 4/3` with `LENGTH 1/8t3:2` write triplets; `LENGTH 5/16` writes the 1.25-quarter note.
- Commands, once per plan (50 in all): `midigenesis mgl compile PLAN --seed 1 --out X.mid --project X.mgproj`, then
  `midigenesis export X.mgproj --dir OUT --no-audio`.
- Count notes and rests whose value and dots do not give their `<duration>`, per song. List the plan data in
  `X.mgproj` that is neither in the MIDI file nor in `export_report.json`.
- Pass rule: the gap is confirmed if the planted plan has at least one mismatch and at least one unlisted kind.
  If the planted plan has none, the reading above is wrong, and tasks 1 and 2 are withdrawn. Report the 24 plans as
  counts per song, without a threshold.

**Protocol 2, RP-523: REAPER with the current MIDI version.** Use RP-218 as written
(`after-t6/rp-218-reaper-comparisons.md` with its three notes). Its fixtures should gain one triplet song. For scores,
a notation program must be installed first. Question for the owner: which one may be installed for MG-1229?

## A paper line to correct

`docs/lab/paper/assertionoutline.md:395` says that no MidiGenesis export "was read back by another tool or opened in a
DAW". `docs/lab/paper/manuscript.md:411` reports the REAPER import of 41 MIDI files on 2026-12-01. The outline line
should name that import and keep its limit: import only, no listening and no notation program.
`assertionoutline.md:479` and `:487` say that moving an archive to another machine or version is untested. That is out of
date for main, where Linux CI opens archives written on Windows by older builds. It may still hold for the pinned build.

## What I did not check

- No export was made, so the note value and triplet findings come from the code and arithmetic. Protocol 1 checks them.
- The two archive fixtures are small. A move of a large real workspace was not checked.
- The latest green macOS run is older than MG-2645, so its archive test has no macOS result here.
- MG-2082 (tamper-evident history) is recorded pass for evidence folders. I did not confirm that it covers song
  workspaces.
- `backlog.cap_0534.ac02_stale_proposal_merged_when_asked` exists while MG-2169 is pending; the ledger may lag.

**Ledger search words used.** Export, musicxml, archive, re-import, round trip, portable, smf, overlap. For gap 1:
time-modification, tuplet, triplet, note type, note value, notated length, rhythmic spelling, engrav. The nearest is
MG-1561 AC-4 (pending), which is about importing a played take. For gap 2: plan fields, track roles, roles lost. For the rest:
music21, MuseScore, notation reader, third-party reader, clean machine, app version, fsync, power loss, crash, schema
description, self-describing, per revision, sampling settings, parent hash, authorship, bookmark, locality.
