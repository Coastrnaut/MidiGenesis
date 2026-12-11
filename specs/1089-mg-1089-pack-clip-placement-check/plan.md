# Implementation Plan: Pack and clip placement check

**Branch**: `round8/mg-1088-1090-daw` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

A new independent program `mg_oracle_daw_pack PACKDIR REPORT` (oracle family: oracle SMF reader + oracle JSON reader,
no product code) checks a host pack-import report against a producer pack (stems.json v3): `one_origin`,
`clip_intervals`, `clip_trim`, `single_conductor`, `roles`. CTest `daw.pack_placement` runs it on a committed pack
fixture (song, two stems, one clip with nonzero start) and an agreeing report, then on five planted negatives and a
trimmed-clip case made at test time.

## Technical Context

**Language/Version**: C++20 (standard library only), CMake script driver
**Primary Dependencies**: `tests/oracles/fileformat/smf.{h,cpp}` (`parseSmf`, events), `tests/oracles/metric_family/json.{h,cpp}`
(`readJsonFile`, `JValue`); `mg_add_oracle_target` (cmake/MidiGenesisOracles.cmake) so the independence check lists it
**Storage**: pack directory and report file on disk (read only)
**Testing**: CTest `daw.pack_placement`; targeted: `^daw\.`, `^governance\.oracle_independence$`,
`^governance\.r8_oracle_contamination$`, `^(governance|docs)\.`
**Target Platform**: Windows x64 of record; portable C++
**Project Type**: native test tool
**Performance Goals**: < 60 s (SC-004)
**Constraints**: files under `tests/daw/` plus the include line in `tests/CMakeLists.txt` (already added by MG-1088);
no product headers (oracle independence); no DAW, network or evidence access
**Scale/Scope**: fixture of 2 stems, 1 clip (2 clip files), ~20 notes; 6 planted cases

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: C++/CMake only. |
| II Offline, deterministic | Pass: no network; sorted multiset compare. |
| IV Verified MIDI correctness | Pass: independent SMF reader; every stem and clip note compared. |
| V Test-first | Pass: fixture, agreeing report and planted rows with expected lines before the program. |
| VI No unsupported claims | Pass: host pack run stays "not run"; trim is reported, never agreement. |

Post-design re-check: Pass.

## Project Structure

```text
tests/daw/
├── CMakeLists.txt                 # + mg_oracle_daw_pack target and daw.pack_placement
├── pack_check.cpp                 # the program (oracle family)
├── PackPlacement.cmake            # driver: agree, planted rows, trim case
├── pack_planted.txt               # name|check|count|old|new|state|fragment (state DIFFER or info)
└── fixtures/pack/
    ├── stems.json                 # v3 subset (ppq, tempos, meters, song, stems, clips)
    ├── pack_song.mid, stems/01-Keys.mid, stems/02-Bass.mid, clips/outro/01-Keys.mid, clips/outro/02-Bass.mid
    └── report.json                # agreeing pack report (schema 2, pack true, item source)
```

## Design

1. Read stems.json (ppq, tempos, meters, song.file, stems, clips) and the report; refuse a report without
   `schema_version` 2 and `pack` true ("not a schema 2 pack report", exit 1); usage errors exit 2.
2. Host positions to ticks with the MG-1088 rule (llround(qn*ppq), off grid beyond 1e-6 QN). Note tuples (channel,
   pitch, velocity, start, end) compared as sorted multisets, lines in the MG-1088 forms with the item's source as tag.
3. `roles`: map source → items; each non-excluded stem file and each clip file exactly once; song file or unknown
   source is a difference; stem item track name == stem name.
4. `one_origin`: stem item start tick == 0; notes == song track `index` notes (independent reader, FIFO pairing).
5. `clip_intervals`: clip item start tick == start_tick; end tick <= start_tick + length_ticks; notes == clip file
   notes + start_tick. `clip_trim`: end tick < declared end → info line "clip <name> <file>: item ends at Q, declared
   end Q (trimmed by N ticks)".
6. `single_conductor`: for each stems.json tempo change: markers at its QN with matching BPM (1e-3) exactly once;
   for each meter change: markers at its QN with timesig_num > 0 and matching n/d exactly once; any marker whose QN
   is not a declared change position is "extra marker".
7. Output: `<check> agree|DIFFER|info[ - lines joined by "; "]` per check in the order roles, one_origin,
   clip_intervals, clip_trim, single_conductor; then `pack placement: checks=5 differ=D info=I`.

## Complexity Tracking

None.
