# Implementation Plan: Exports keep what they drop today, part 1 of 2 (MG-2118)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

About 7 h in total, so the item is split into four parts (proposed ids MG-2118a..d, allocated by the lead); one spec folder, one
tasks.md phase per part.

| Part | ACs | Size | Files |
|---|---|---|---|
| MG-2118a | AC-1 tuning gaps kept by key tuning | ~2 h | src/midi/tuning_table.cpp, src/export/package.cpp (drop report) |
| MG-2118b | AC-2 hairpins, pedal marks, tempo words in the score | ~2.5 h | src/export/package.cpp (toMusicXml) |
| MG-2118c | AC-3, AC-4 controller round trip and untouched points | ~2 h | tests first; src/midi/smf.cpp only where a test fails |
| MG-2118d | AC-5 bridge tempo offset (already met by MG-1585) | ~0.5 h | tests/core_standalone/template_tempo_check.cpp |

Parts b and a both touch src/export/package.cpp in different functions; run them in one slot or one after the other.

## Technical Context

**Language/Version**: C++20; all parts in Qt-free mg_core.
**Testing**: Qt-free check programs (tests/core_standalone), registered in tests/core/CMakeLists.txt or tests/generators/CMakeLists.txt.
**Constraints**: songs without tuning gaps, controllers or tempo runs export byte-identically; no provider calls; no metric rows.
**Goldens**: no committed MusicXML or MIDI golden holds a song with controllers or tuning gaps
(tests/fixtures/r6_export/planted.export_report.json has no `controllers` item; tests/fixtures/musicxml/ holds input scores only);
T001 re-checks before implement.

## Constitution Check

- Qt-free core, offline, no provider: PASS.
- Historical fixtures: intended byte changes only for songs with swells, sustain, tempo runs or tuning gaps (spec Clarifications);
  none is in a committed golden (re-checked by T001). PASS.

## Design

### a. Tuning gaps (AC-1)

`applyTuning` (src/midi/tuning_table.cpp:294) today plays a note without a free channel on its part's channel with whatever bend
that channel has, and counts it in `missing`. Change: for each such note, insert before its note-on, on the part's track, a MIDI
Tuning Standard real-time single-note tuning change (`F0 7F 7F 08 02 00 01 <key> <xx> <yy> <zz> F7`, tuning program 0) giving the
key its tuned frequency, and after its note-off the same message restoring the key's equal-tempered value; at the start of the
track, once, RPN 0x0003 (tuning program select) = 0 on that channel. `SmfTuningGap` gains `bool keyTuned` (true for these);
`describe()` says "tuned by key". `makeExportDropReport` (src/export/package.cpp:1225) adds one item per gap: kind `tuning_gap`,
disposition `changed` when key-tuned, `dropped` for the unreadable-record case (track -1) and for same-key overlaps on one channel
(counted separately on the gap as `sameKeyOverlaps`). Songs without a tuning record never reach
this code. Test `backlog.cap_0501.ac01_fix_remaining_midi_export_drop` (tests/core_standalone/tuning_gap_kept_check.cpp): a 19-tone
song with more simultaneous distinct bends than free channels; read back, every note has either a bend or a key tuning message
giving its pitch within 1 cent; the report has no `dropped` MIDI item; a song without tuning gives the same bytes as before (hash
recorded on main). Planted fault `still-dropped` (the report built with keyTuned forced false must show `dropped`).

### b. Score dynamics (AC-2)

In `toMusicXml` (src/export/package.cpp ~479), before the `controllers` drop, derive per part:
- wedges from CC 11 / CC 7 runs (one direction, change >= 16, length >= one beat): `<direction><direction-type><wedge type="crescendo|diminuendo"/>`
  at the run start and `<wedge type="stop"/>` at its end, placed by measure and offset like the existing dynamics marks (~587);
- pedal marks from CC 64 (value >= 64 down, < 64 up; not on the drum part): `<pedal type="start|stop" line="yes"/>`;
- tempo words: two or more successive falling (rising) tempo points -> `<words>rit.</words>` (`accel.`) at the first, part 1 only.
The `controllers` item then counts only the events not turned into marks ("<n> of <m> controller events not written"); when all are
written it is left out. `checkMusicXmlStructure` must still pass. Test `backlog.cap_0501.ac02_keep_dynamics_musicxml_export`
(tests/core_standalone/musicxml_expression_marks_check.cpp): a part with an expression swell (MG-2171 shape), sustain at bar starts and
a ritardando; 1 crescendo, pedal start/stop pairs at the bar starts, 1 "rit."; read back with readMusicXml without errors; a song
without controllers equal to its pre-change bytes. Planted fault `marks-missing` (the score with wedges stripped must fail).

### c. Controller round trip (AC-3, AC-4)

Test first: tests/core_standalone/controller_roundtrip_check.cpp, two tests:
- `backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu`: a track with an MG-2171 expression swell, sustain pedal and notes that
  start together; `compositionToSmf` -> `writeSmf` -> `readSmf` -> `smfToComposition`; controls equal (tick, type, a, b, order) and
  the canonical note order equal (start, pitch).
- `backlog.cap_0501.ac04_keep_imported_cc_curve_export`: an SMF fixture written in the test with a dense CC 1 curve (one point every
  10 ticks, two at one tick); import, export, the CC events equal; then `roll::applyExpressionEdit` on one span and export: every point
  outside the span equal.
Only where a case fails: fix the writer (src/midi/smf.cpp ~614-626, controllers before note-ons at equal ticks is kept) or the reader
(~930) in this part, keeping V1/V2/V3 version behaviour unchanged for other inputs. Planted faults `resampled-curve` (the test thins the
exported curve to every other point; must fail) and `order-swapped`.

### d. Bridge tempo (AC-5)

MG-1585 (src/arrange/templates.cpp ~386) already places each interior tempo change at the same offset from its section start, tested by
`backlog.cap_0211.ac02_template_keeps_tempo_ramp`. Add to tests/core_standalone/template_tempo_check.cpp a case with a section of type
bridge whose tempo changes two bars after its start, adapted to a template that moves the bridge, and register the same program a
second time as `backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl` with an argument selecting that case. Planted fault
`absolute-bar` (the case checks a copy where the change is moved to its old absolute bar; must fail).

## Project Structure

```text
src/midi/tuning_table.cpp, include/midigenesis/midi/smf.h (SmfTuningGap.keyTuned)
src/export/package.cpp
src/midi/smf.cpp (only if part c finds a gap)
tests/core_standalone/{tuning_gap_kept,musicxml_expression_marks,controller_roundtrip}_check.cpp (new), template_tempo_check.cpp
tests/core/CMakeLists.txt
```
