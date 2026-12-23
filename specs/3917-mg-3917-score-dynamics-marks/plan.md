# Implementation Plan: Score dynamics marks (MG-3917)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: `specs/3917-mg-3917-score-dynamics-marks/spec.md`; parent plan section b of
`specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2/plan.md`.

## Summary

`toMusicXml` (src/export/package.cpp) drops a part's controller events as a whole today, with one `controllers` item. Before that
drop, the change derives a list of score marks per part:
- hairpins from runs of controller 11 and controller 7 (one direction, total change of at least 16, at least one quarter note long);
- pedal start and stop from controller 64 on parts that are not percussion parts;
- in part 1 only, "rit." and "accel." from runs of two or more slower (faster) tempo changes.

Each mark has a tick and an order. The marks are written by the same placing rule as the tempo marks (`flushTempi`: written when the
measure reaches their tick, with an `<offset>` when the tick falls inside a note or rest). The `controllers` item counts only the
events that are not part of a mark. A part with no marks writes exactly the bytes it writes today.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core only (Qt-free)
**Testing**: `musicxml_expression_marks_check` in mg_core_tests, registered as `backlog.cap_0501.ac02_keep_dynamics_musicxml_export`
**Target Platform**: Windows x64 of record; Linux and macOS build the same core
**Constraints**: a score without marks keeps its bytes (FR-006); `checkMusicXmlStructure` passes; the MIDI export is not touched
**Scale/Scope**: about 90 lines of product code, one test
**Goldens**: no committed MusicXML output exists (tests/fixtures/musicxml holds input scores only). No committed report holds the
text "controller events not written". The two SHA pins in tests/core_standalone/musicxml_fidelity_check.cpp are checked at
implement time. The plain song has no controllers and one tempo, so it cannot move. The generated synthwave song moves only if
the composer writes CC 11/7 runs, CC 64 or tempo runs. If it moves, the pin gets a version-change note with the previous value, as
earlier pins did.

## Design

1. **Marks of a part** (new helper in the anonymous namespace of package.cpp): `std::vector<ScoreMark> scoreMarks(const Track&,
   bool perc, int ppq, Tick endOfScore, Tick lastNoteEnd, std::size_t& written)`.
   - Controller runs: for controller 11 and then 7, take the part's ControlChange events of that number in stored order. A run
     starts at an event and extends while each next value moves strictly in the direction of the first step. It is written when
     |last - first| >= 16 and last.tick - first.tick >= ppq. It gives a start mark (`crescendo` or `diminuendo`) at the first
     tick and a `stop` mark at the last tick. The next run starts at the last event of this one, so a rise then a fall shares its
     turning point. Every event of a written run counts as written once.
   - Pedal: the part's controller 64 events in stored order when `!perc`. A value of 64 or more while up gives `start`; below 64
     while down gives `stop`; every one counts as written. A press still down at the end gives `stop` at min(lastNoteEnd,
     endOfScore).
   - Events at or after `endOfScore` are not written and not counted.
   - Order at one tick: stops before starts (hairpin stop, pedal stop, hairpin start, pedal start), then in stored order.
2. **Tempo words** (part 1): over `laterTempi`, with the tempo at tick 0 as the first "before", find runs of two or more
   successive changes that are each strictly slower (faster) than the one before. Each run gives one word mark at the tick of its
   first change, written right after that change's metronome direction.
3. **Writing**: `flushTempi(pos, until)` writes, in this order, the tempo directions with tick < until, the part's marks with tick
   < until, then the chord symbols, as today. Tempo words come right after their metronome. The final safety flush of the last
   measure also takes marks at `endOfScore` (an open pedal closed at the score's end). XML (contracts/score-marks.md):
   `<direction placement="below"><direction-type><wedge type="crescendo|diminuendo|stop"/></direction-type>[<offset>]</direction>`,
   `<direction placement="below"><direction-type><pedal type="start|stop" line="yes"/></direction-type>[<offset>]</direction>`,
   `<direction placement="above"><direction-type><words>rit.|accel.</words></direction-type>[<offset>]</direction>`.
   The `<offset>` is written only when not 0.
4. **Report**: with m = t.controls.size() and n = m - written: n == m keeps today's text and the unsupported line; 0 < n < m gives
   "<n> of <m> controller events not written" and keeps the unsupported line; n == 0 gives no item and no unsupported line.

## Constitution Check

- II Offline deterministic core: mg_core only; the marks are a pure function of the song. Pass.
- IV Verified correctness: the score passes the structure check and reads back; the test reads the score text. Pass.
- V and VI: one targeted test with a planted fault (`marks-missing`); what is still not written stays in the report with a
  count. Pass.
- Byte stability: songs without marks keep their score bytes (FR-006); stored songs and MIDI are untouched. Pass.
Re-checked after design: no change.

## Project Structure

```text
src/export/package.cpp                                   # scoreMarks, tempo words, flushTempi, controllers item
tests/core_standalone/musicxml_expression_marks_check.cpp
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/core_standalone/musicxml_fidelity_check.cpp        # only if the generated song's pin moves (version-change note)
```

## Complexity Tracking

None.
