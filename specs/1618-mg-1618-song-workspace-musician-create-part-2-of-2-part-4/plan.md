# Implementation Plan: MusicXML import never makes empty tracks

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Coverage only. Add `emptyParts()` to tests/core_standalone/musicxml_import_check.cpp and run it inside the `round_trip` mode, so the ledger
test `backlog.cap_0220.ac04_musicxml_import_round_trip` also proves: an exported song with an empty track comes back with only its tracks of
notes; a hand-written two-part score whose second part holds only rests imports as one track; every imported track has notes. No product
change is expected.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/export) | **Storage**: none (strings in memory) | **Testing**:
`mg_test_program(mg_core_tests musicxml_import_check ...)`, registered by `mg_round_trip_test` | **Target Platform**: Windows x64 (CI: Linux,
macOS) | **Project Type**: library check | **Performance Goals**: trivial | **Constraints**: Qt-free; MG-1603 assertions unchanged |
**Scale/Scope**: one test file

## Code read

- src/export/musicxml_import.cpp:522-534 (in `readPart`): after `joinTies(t)`, `if (t.notes.empty()) return;` leaves a part without notes
  out; other parts are pushed in order. Line 338: when no track is left, `musicxml.no_notes` "the score has no notes".
- src/export/package.cpp:421-425 (`toMusicXml`): tracks without notes are skipped, so an export never writes a rest-only part; the import
  guard is reached only by scores of other programs.
- tests/core_standalone/musicxml_import_check.cpp: `roundTrip()` at 69-121 (three tracks, F1 at least 0.99, per-track counts); `scoreOf()`
  at 125-130 builds a one-part score; `note()` at 132; the mode dispatch at 345; bad_files has the all-rests refusal at 209.
- tests/core/CMakeLists.txt:513-516 `mg_round_trip_test` (TIMEOUT 120, PASS "<program> <mode>: OK"); line 524 registers the ledger test.

## Design

1. After `scoreOf` and `note`, add `std::string twoPartScore(const std::string& first, const std::string& second)`: the same header as
   `scoreOf` with `<score-part id="P1"><part-name>Horn</part-name></score-part><score-part id="P2"><part-name>Tacet</part-name></score-part>`
   and two parts of one measure each (`<attributes><divisions>1</divisions></attributes>` in the first measure of each).
2. Add `int emptyParts()`:
   a. `Composition c = gridSong(); c.tracks.push_back(Track{})` named "Empty" with no notes; export, import: 3 tracks, each `!notes.empty()`,
      names Lead, Chords, Drums in order.
   b. `twoPartScore(note("C5", 4), "<note><rest/><duration>4</duration></note>")`: ok, 1 track, 1 note, pitch 72.
   c. `twoPartScore(rest, note("C5", 4))`: ok, 1 track (order kept, the first part left out).
   d. Over every song read in this mode, `std::none_of(tracks, notes.empty())`. Returns 0 or failures.
3. Dispatch at 345: `mode == "round_trip" ? roundTrip() + emptyParts() : ...` so the ledger test name runs both.

## Constitution Check

Qt-free core test only. PASS. MG-1603 results unchanged (FR-004). PASS. Offline; no provider or spend; no metric rows. PASS. No stored
field. PASS. No GUI. Post-design: PASS.

## Project Structure

```text
tests/core_standalone/musicxml_import_check.cpp
```

## Complexity Tracking

None. About 45 min; no split.
