# Implementation Plan: DAW report schema 2 and exact comparator

**Branch**: `round8/mg-1088-1090-daw` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Extend the existing REAPER ReaScript report with `schema_version` 2 (per-take `note_list` and `event_list`) and extend
`mg_repo_check daw-reaper-reports` with two exact checks, `notes_exact` and `controls_exact`, that compare the host
tuples with the independent SMF oracle's events as sorted multisets in whole ticks. Schema 1 reports keep their lines
and `comparison.json` bytes. Native CTest fixtures under `tests/daw/` (one tiny SMF 1 file in 7/8 then 4/4 with a
tempo change, one agreeing schema 2 report, seven planted negatives made at test time, and one schema 1 run with a
record written by the comparator before this feature).

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`, tools/repo_check), ReaScript Lua 5.4 (host script, not executed here),
CMake script drivers
**Primary Dependencies**: independent SMF reader `tests/oracles/fileformat/smf.h` (`parseSmf`, `Event`, `tempoList`,
`meterList`); existing comparator `tools/repo_check/checks/daw_reports.cpp` (`reaperCompare`, `reaperRun`)
**Storage**: run directories on disk (`inputs/manifest.json`, `inputs/*.mid`, `reports/*.json`, `comparison.json`)
**Testing**: new CTests `daw.reaper_schema2_exact`, `daw.reaper_schema1_unchanged` (tests/daw/); targeted:
`governance.daw_reaper_reports`, `governance.daw_ableton_reports`, `^(governance|docs)\.`, the repo_check suite
(`repo_check\.`)
**Target Platform**: Windows x64 of record; the checks are portable C++ (Linux/macOS CI build them too)
**Project Type**: native tool plus host script
**Performance Goals**: each test < 60 s (SC-004)
**Constraints**: S10 first writer of `tools/daw/reaper_import_check.lua` (MG-1090 next); S1 test registration list
(`tests/CMakeLists.txt` include line); no REAPER, no Lua interpreter, no network; no edits to `.autonomy/evidence`
**Scale/Scope**: fixture of about 20 notes and 10 control events; 7 planted negatives

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: C++ and CMake only; no new Python. |
| II Offline, deterministic | Pass: no network; comparator output is deterministic (sorted multisets). |
| IV Verified MIDI correctness | Pass: every note and control event compared with the independent reader, never the product reader. |
| V Test-first | Pass: fixture and planted negatives with hand-stated expected lines before the code. |
| VI No unsupported claims | Pass: host runs stay "not run" (FR-011); no guide or support text changes. |
| VII Provenance | Pass: archived evidence and schema 1 records untouched (FR-007). |

Post-design re-check: Pass.

## Project Structure

```text
tools/daw/reaper_import_check.lua             # schema_version 2; take_report adds note_list and event_list
tools/repo_check/checks/daw_reports.cpp       # schema detection; notes_exact / controls_exact; header comment
tests/CMakeLists.txt                          # include tests/daw/CMakeLists.txt (S1)
tests/daw/
├── CMakeLists.txt                            # daw.reaper_schema2_exact, daw.reaper_schema1_unchanged
├── ReaperSchema2Exact.cmake                  # driver: agreeing run, then each planted case
├── planted.txt                               # name|check|old text|new text|expected line fragment
└── fixtures/
    ├── odd_meter_schema2/inputs/{manifest.json,odd_meter.mid}, reports/odd_meter.json
    └── odd_meter_schema1/inputs/{manifest.json,odd_meter.mid}, reports/odd_meter.json, comparison.json
```

## Design

1. **Schema detection** (`reaperRun`): `schema_version` absent or 1 → existing path only; 2 → existing checks plus
   `notes_exact` and `controls_exact` appended after `markers`; other → print "<file>: unsupported report schema N",
   count as bad. The schema value is not written into `comparison.json` for schema 1 runs (byte identity); for schema 2
   runs the record carries `"report_schema": 2` per file.
2. **File side**: per channel-bearing file track (same order as `reaperExpected`), pair note-on/off first in first out
   per (channel, key) from the oracle's event list (velocity-0 note-on is already a NoteOff in the oracle), giving
   (channel, pitch, velocity, start tick, end tick, muted=false). Controls: every Cc, Program, Bend, Pressure, Poly
   event as (kind, channel, number or -1, value, tick).
3. **Host side**: from each MIDI item's `midi.note_list` / `midi.event_list`, positions from `start_qn`/`end_qn`/`qn`.
   Convert to ticks: `t = llround(qn * division)`; if `|qn - t/division| > 1e-6` the tuple keeps a marker "off grid"
   and can match nothing. Division > 500000 → the run fails ("division too fine for the 1e-6 QN tolerance").
4. **Compare**: sort both vectors, walk them as multisets (std::set_difference on sorted vectors keeps duplicates),
   print "file note missing in host: ..." and "host note not in file: ..." lines (positions printed as QN with the
   file's tick in brackets), at most 20 per track and check, then "... and N more".
5. **Lua**: in `take_report`, collect notes into `note_list` (sorted by start_ppq, channel, pitch, end_ppq, velocity)
   and every CC-type event into `event_list` (decoding per the Clarifications); `project_report` sets
   `schema_version = 2`. The script is not run here; its output shape is the contract in
   [contracts/report-schema-2.md](contracts/report-schema-2.md).
6. **Fixtures**: the MIDI file is written once from a hand table (bytes listed in research.md); the schema 2 report is
   written to agree with it; the schema 1 report is the same without the two lists and without `schema_version`, and
   its `comparison.json` is produced with `--write` by the comparator built before this feature (commit dcccaded1)
   and committed unchanged.

## Complexity Tracking

None.
