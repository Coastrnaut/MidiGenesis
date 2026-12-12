# Implementation Plan: Odd-meter tempo map, common origin and one conductor in the production MIDI pack

**Branch**: `round8/mg-1037-1041-smf` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

Prove with the independent oracle that the production MIDI pack keeps one conductor and absolute ticks in an
odd-meter song with tempo changes, and add the two small product changes the acceptance needs: `bar` on each
`stems.json` meter entry and the host note plus meter bars in the import checklist. The product test tool of MG-1038
(`smf_contract_tool`) gains a `pack <case> DIR` mode; the oracle gains `--bars FILE` (bar starts and microseconds
from the file's own events); a CMake driver compares both with hand-typed expectations under
`tests/export/smf_contract/`.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free); oracle standard C++ only; CMake script driver
**Primary Dependencies**: `exportProductionMidi`, `buildProductionSmf`, `stemSmf` (src/export/production_midi.cpp);
`mg_oracle_smf` (`--tuples`, new `--bars`)
**Testing**: CTest `export.smf_pack_timebase` (new); existing `core.*production*`, `oracle.*`, Qt unit
`test_production_midi` rerun as targeted tests
**Constraints**: no SMF byte change (FR-009); stems.json stays version 2 (additive `bar`); S16 first writer of
production_midi.cpp; implement after MG-1038 (shares the test tool and driver folder)
**Readers of changed text**: research R6 (no pinned hash; substring and repeat checks only)
**Scale/Scope**: two fixtures (AC04 map, AC03 three changes), four tracks each

## Constitution Check

| Principle | Status |
|-----------|--------|
| IV Verified MIDI correctness | Pass: independent oracle, hand expectations. |
| V Test-first | Pass: expectations and planted values before code. |
| Qt-free core | Pass: production_midi is mg_core; test tool in mg_core_tests. |
| Determinism / goldens | Pass: SMF bytes unchanged; checklist and stems.json text additions are reviewed (pins if any). |
| Oracle independence | Pass: `--bars` is standard C++ in tests/oracles; no product include. |

Post-design re-check: Pass.

## Project Structure

```text
src/export/production_midi.cpp            # meter entries gain "bar"; checklist meter lines name the bar; host note line
tests/oracles/fileformat/smf_main.cpp     # --bars FILE
tests/oracles/fileformat/tuples.cpp/.h    # barStarts(meters, tempos) helper (oracle side)
tests/export/smf_contract/
├── smf_contract_tool.cpp                 # + pack <case> DIR (cases timebase_ac04, timebase_ac03)
├── SmfPackTimebase.cmake                 # driver
├── expected/timebase_*.txt               # hand-typed bars, seconds, stem notes, conductor, stems.json fields
└── planted/timebase_*.txt                # note moved one tick, stripped silence, wrong meter bar
```

## Design

1. Fixture `timebase_ac04` (480 PPQ): meters 7/8 at bar 1, 4/4 at bar 3; tempos 120 at bar 1, 90 at bar 3; tracks
   Drums (ch 9, first note at bar 3 tick 3360, ends bar 5), Bass (notes from 0 to bar 3 end), Keys (to bar 4 end, a
   note at tick 2400 = bar 2 beat 4), Lead (to bar 5 end). Fixture `timebase_ac03`: three tempos and three meters
   (Clarifications) over six bars.
2. `pack` exports with `exportProductionMidi` into DIR (fresh name each run) and prints nothing else.
3. Driver: for the song and each stem run `mg_oracle_smf --tuples` (notes, tempo, meter) and `--bars` (bar start
   ticks and microseconds); compare stem tuples with the song's tuples of the same track id; compare each stem's
   tempo/meter with the song's; compare bars with expectations; read `stems.json` with `string(JSON)` for meter
   `bar`, `first_tick` and names; grep the checklist for the meter lines and the host note.
4. Product: in the stems.json meter loop add `e["bar"] = mc.bar + 1`; checklist meter line
   `- [ ] Time signature N/D at tick T (bar B)`; after the "Every stem file starts at bar 1" line add the host note.

## Complexity Tracking

None.
