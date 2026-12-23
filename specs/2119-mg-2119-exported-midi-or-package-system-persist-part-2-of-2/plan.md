# Implementation Plan: Exports keep what they drop today, part 2 of 2 (MG-2119)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

About 7.5 h in total, so it is split into five parts (proposed ids MG-2119a..e, allocated by the lead; one folder, one tasks.md phase
each):

| Part | AC | Size | Files |
|---|---|---|---|
| MG-2119a | AC-1 score keeps or reports | ~2 h | src/export/package.cpp toMusicXml |
| MG-2119b | AC-3 bank order and role | ~1 h | test first; src/midi/smf.cpp only on a gap |
| MG-2119c | AC-4 atomic export | ~1 h | test only (studio fault switches); code only on a gap |
| MG-2119d | AC-5 plan fields | ~2.5 h | src/midi/song_marks.cpp, include/midigenesis/midi/song_marks.h |
| MG-2119e | AC-6 neighbours and section names | ~1 h | test first; src/export/bundle_recovery.cpp only on a gap |

MG-2119a and MG-2118a/b all touch src/export/package.cpp, in different functions. Schedule them in one slot, or one after the
other.

## Technical Context

**Language/Version**: C++20, Qt-free mg_core. The AC-4 test links mg_studio_cli, as export_take_check does.
**Testing**: tests/core_standalone and tests/cli/studio check programs, registered in tests/core/CMakeLists.txt.
**Constraints**:
- Default exports keep their bytes, except scores that gain a key-change report item (part a).
- No provider calls and no metric rows.

**Goldens**: no committed MusicXML golden exists (tests/fixtures/musicxml holds input scores only). MIDI files with song marks have no
committed hash (MG-1527 tests compare read-back values). T001 re-checks this.

## Constitution Check

- Qt-free core: PASS.
- Offline: PASS.
- Locks and transactions: untouched.
- Fixture hashes: unchanged by default.
- Opt-in marks: they keep the MG-1532 opt-in.

## Design

### a. Score keeps or reports (AC-1)

What already holds:
- tempo and key changes after the last measure are reported (package.cpp ~398, ~406);
- tempos inside the song are written as metronome directions at their position (~567);
- same-pitch copies at one onset go to their own voice (MG-1267/1268, ~484).

The silent loss is at ~553. A key change is written only when `keyXml(key)` differs from the bar before, and `keyAtBarOf` keeps only
the last change of a bar. So two changes in one bar lose the first, and a change to a key with the same signature (for example
A minor to A aeolian) writes nothing. The fix, in the loop over c.keyChanges (~406), adds report items for every change inside the
song:
- one that an equal-bar later change replaces gets `key_change` / `dropped` ("replaced by a later key change in bar N");
- one whose signature equals the bar before gets `key_change` / `changed` ("same signature as before; written as no change").

The written score bytes do not change. Only the report gains items.

Test `backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports` (tests/core_standalone/musicxml_keeps_or_reports_check.cpp) uses a
song with:
- 3 tempo changes (one mid-bar);
- key changes at bars 3 and 5, plus a second change at bar 5;
- a doubled note;
- a note over 2 bars.

It reads the score back with readMusicXml and checks that:
- each tempo is present;
- the bar-3 and bar-5 keys are present;
- the first bar-5 change is reported `dropped`;
- both doubled notes are present;
- the tied durations sum to the source length.

Planted fault `silent-key` (the report filtered of key items must fail).

### b. Bank order and role (AC-3)

V3 (src/midi/smf.cpp ~606-620) writes the tick-0 bank controls, then the program, then the other controls. Import (~961) takes the role
from an mg:role mark, otherwise from `inferRole(channel, program)`.

Test `backlog.cap_0502.ac03_bank_select_before_program` (tests/core_standalone/bank_order_roundtrip_check.cpp) exports two tracks:
- program 49 with controls stored in the order program, CC32 2, CC0 1;
- a drum track with a bank.

It checks:
- the written order is CC0, CC32, program;
- after import and re-export, the bytes are equal;
- the imported role equals the exported role (no mark; inferRole).

Only on a failure, fix smf.cpp in this part. V1/V2 stay as they are, for hash reproduction. Planted fault `program-first` (the test
reorders the written events; must fail).

### c. Atomic export (AC-4)

The MIDI, MusicXML and package writers use midi::writeFileAtomic (smf.cpp:1052 -> platform::saveAtomic). The studio export has the
fault switches `Host::ExportFaults::outputSave` and `reportSave` (studio_core.h:142).

Test `backlog.cap_0502.ac04_atomic_export` (tests/cli/studio/export/atomic_export_check.cpp, linking mg_studio_cli like
export_take_check):
- for each SaveStep Create, Write, Flush and Replace, run studio export of a .mid and a .musicxml over existing files;
- each time, the old bytes are kept and no `.*.tmp` is left in the folder;
- then run once with no fault: the new file is complete, and its bytes equal a direct writeSmf of the song.

The kill case is already proven at the writer level (core.util_save_atomic_kill); the test names it in its log. Planted fault
`partial-write` (the test writes half the bytes straight to the target with no fault switch; the check must fail). Code changes only
if an export path is found that does not go through writeFileAtomic. T010 greps for `std::ofstream` in src/export and
src/cli/studio export code.

### d. Plan fields (AC-5)

Song marks (src/midi/song_marks.cpp, opt-in, MG-1527/1532) carry chords and roles. Two mark kinds are added:
- `mg:section {"bars":..,"energy":..,"label":..,"tension":..,"type":..}` on track 0 at each section's start tick;
- `mg:motif {"degrees":[..],"durations":[..],"id":..,"provenance":..}` on track 0 at tick 0, in c.motifs order.

The JSON keys are sorted, as mg:chord is. `tension` is written only when declared, as MG-3846 does in the package.

On import:
- `isSongMark` also recognises both kinds;
- readChordMarks's sibling `readPlanMarks` sets c.sections from the mg:section marks (startBar from the tick). These replace the
  sections that the plain markers give; the markers are still written, so other readers see them;
- c.motifs is set from the mg:motif marks;
- a mark that cannot be read warns `import.plan_mark_ignored` and is left out.

Files without these marks read exactly as before.

Test `backlog.cap_0502.ac05_plan_fields_round_trip_midi` (tests/core_standalone/plan_marks_roundtrip_check.cpp) checks:
- with marks on, chords, sections (energy, tension), motifs and roles are equal after the round trip;
- without marks, the bytes are equal to compositionToSmf alone;
- a malformed mark gives the warning.

Planted fault `energy-dropped` (the read-back with energy reset must fail).

### e. Neighbours and section names (AC-6)

Bundle replace (package.cpp ~1574-1610) moves the old folder to `<safe>.previous-<token>`, renames staging, and puts the old one back
on failure. previousTokens (bundle_recovery.cpp:78) accepts only folders equivalent to `<safe>.previous-<valid token>`.

Test `backlog.cap_0502.ac06_replace_keeps_similar_folder` (provisional name; tests/core_standalone/bundle_neighbour_check.cpp) sets
up:
- a bundle "song";
- neighbours "song 2", "song.previous-x" (not a valid token), "song.partial-x", and "Song" where the volume tells it apart from
  "song";
- for each `failAfterFile` point and a rename fault, it hashes every neighbour's files before and after.

Section names: sectionClips for sections "Verse/1" and "Verse:1" gives two folder names; parseClips of a list with both names is
refused with `duplicate name`.

Only on a failure, fix bundle_recovery.cpp or production_midi.cpp. Planted fault `touch-neighbour` (the test edits one neighbour
file; the check must fail).

## Project Structure

```text
src/export/package.cpp (a), src/midi/smf.cpp (b, only on a gap), src/midi/song_marks.cpp + include/midigenesis/midi/song_marks.h (d)
tests/core_standalone/{musicxml_keeps_or_reports,bank_order_roundtrip,plan_marks_roundtrip,bundle_neighbour}_check.cpp
tests/cli/studio/export/atomic_export_check.cpp
tests/core/CMakeLists.txt
```
