# Implementation Plan: Section clips in the production MIDI pack

**Branch**: `round8/mg-1037-1041-smf` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

`ProductionOptions` gains an optional list of clip requests. `exportProductionMidi` validates them before writing
(`production.clip_range`), then writes `clips/<safe name>/NN-<track>.mid` per clip and track with region-local ticks,
the conductor reduced to the region and the crossing-note policy (cut-and-report tails, listed pickups, explicit
sustain at the edges). `stems.json` becomes version 3 with a `clips` array; the checklist lists the clips. The
independent production oracle accepts version 3 and checks clip files. A driver in `tests/export/smf_contract/`
compares clip files with hand-written boundary events.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free); oracle standard C++; CMake driver
**Primary Dependencies**: production_midi.cpp/.h; midi::SmfFile and writeSmf; oracle production.cpp and smf.cpp
**Testing**: new CTest `export.smf_pack_clips`; existing `oracle.production*`, `governance.r6_oracle_smf_parity`
(production_clean / production_note_count patterns accept any file count), `cli.midi_export`, Qt
`test_production_midi`, Studio export tests rerun as targeted tests
**Constraints**: without clips no SMF byte change (FR-008); S16 after MG-1039; oracle stays independent
**Scale/Scope**: one fixture song (16 bars, four tracks), three clips, five invalid requests

## Constitution Check

| Principle | Status |
|-----------|--------|
| IV Verified MIDI correctness | Pass: clip files read by the independent oracle and hand expectations. |
| V Test-first | Pass: boundary expectations and planted values first. |
| Qt-free core | Pass: production_midi is mg_core. |
| Determinism | Pass: clips are pure functions of the composition and options; repeat identity covered by MG-1041. |
| No silent change | Pass: every cut, pickup and sustain edge is reported in stems.json. |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/export/production_midi.h   # ClipRequest, ClipReport; ProductionOptions::clips; ProductionResult clip reports
src/export/production_midi.cpp                 # validateClips, buildClipSmf, stems.json v3 clips, checklist clip section
tests/oracles/fileformat/production.cpp        # accept version 3; check clips (length, local ticks, stuck notes, conductor)
tests/export/smf_contract/smf_contract_tool.cpp  # pack-clips <case> DIR [clip specs]
tests/export/smf_contract/SmfPackClips.cmake   # driver; expected/clips_*.txt; planted/clips_*.txt
```

## Design

1. `struct ClipRequest { std::string name; int startBar = 0; int bars = 0; std::string section; }` (1-based start;
   a non-empty `section` resolves to that section's start bar and bars).
2. Validation before staging: name non-empty and unique after `safeName`; start >= 1; bars >= 1; end bar <=
   `c.totalBars()`; section found. Failure: `production.clip_range: clip '<name>': <reason>`.
3. Clip file: conductor events before the start collapse to the state at the start (last tempo, last meter, last key)
   at local 0; events in [start, end) shift by -start; end-of-track at length. Track: notes with start in [s, e) and
   end > e are cut to e (tail entry); notes with start < s < end are skipped (pickup entry); CC64 edges per FR-005;
   other controller events in [s, e) shifted.
4. stems.json: `version` 3; `clips` [] when none; each clip record per data-model.md.
5. Oracle: `version in {1,2,3}`; for v3 each clip: files exist, end-of-track == length_ticks, every note-on paired
   inside, no event >= length except EOT and note-offs at length, notes equal the song's notes in the region (cut and
   shifted) and pickups/tails equal what the oracle derives from the song file.

## Complexity Tracking

None.
