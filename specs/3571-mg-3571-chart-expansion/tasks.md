# Tasks: MG Chart expansion to one editable score

**Input**: specs/3571-mg-3571-chart-expansion/ (spec, plan, research, data-model, contracts)
**Tests**: requested (Constitution V); written and compiled, not run (BUILD-1000).

## Phase 1: Setup

- [X] T001 Record the delivered MIDI SHA-256 of both fixtures in tests/fixtures/chart/expected.tsv (fixture, dialect, sha256)

## Phase 2: Foundational

- [X] T002 Song state in src/mgl/chart_expand.cpp: tempo (`int(60e6 / bpm)` 3 bytes), section (metre meta only when it changes, marker for the first bar, bar starts `num * 4 * 480 // den`), one seeded generator `PyRandom(|SEED|)`, per lane note() with the builder's draws and `max(0, int(t + dt))`, `max(20, int(steps * 120))`, cc() and bend() with int ticks and clamps

## Phase 3: User Story 1 - Rebuild a delivered song exactly (P1)

**Independent test**: both fixtures write bytes with the SHA-256 of expected.tsv.

- [X] T003 [US1] Occurrence placement in src/mgl/chart_expand.cpp: over, the lane-already-plays remark, loop spans, bar mapping with from= and once, the metre remark, skip, stop, inside(), fade, up, vel, anvil layers, KIT drum lanes (error chart.expand.unknown_drum_pitch), controls (DIP, BEND, SWELL, CC) and PUMP
- [X] T004 [US1] Derived lanes and LAYER jobs, mutes (ALL, ring, shortening), note placement with ornaments (/ \ ~), empty-bar remark, section table, unused pattern and missing LAYER section remarks in src/mgl/chart_expand.cpp
- [X] T005 [US1] write_bends (gesture resolution after all notes) in src/mgl/chart_expand.cpp
- [X] T006 [US1] writeSmf (kit.Song.save port: conductor track, lane tracks, pitch groups, same-pitch trim, stable sort by tick and priority, end at now + 1920) in src/mgl/chart_smf.cpp
- [X] T007 [US1] compileChart (read, expand, write) in src/mgl/chart_smf.cpp
- [X] T008 [US1] Test: both fixtures hash to expected.tsv; seed 7 and seed 8 differ only on lanes with looseness or spread, in tests/mgl/chart_expand_check.cpp (written, not run)

## Phase 4: User Story 2 - Explicit timing rules (P1)

**Independent test**: swing cases land on the computed ticks.

- [X] T009 [US2] Funk swing precedence, straight cases and late= with swung() in src/mgl/chart_expand.cpp; kTimingRules reported
- [X] T010 [US2] Test: SWING 58 moves the second sixteenth to tick 139 (before looseness, on a lane with none), unit=4/3 and metre=6/8 stay straight, in tests/mgl/chart_expand_check.cpp (written, not run)

## Phase 5: User Story 3 - Editable score (P2)

**Independent test**: 035 converts to 26 tracks and as many notes as note-ons.

- [X] T011 [US3] toComposition in src/mgl/chart_smf.cpp: one track per lane (name, channel), notes after the trim, CC and pitch bend controls, tempo and metre map, sections from markers, motifId "chart:<event id>@<occurrence id>"
- [X] T012 [US3] Test: track count, note count equals note-ons, a pattern used twice carries two occurrence IDs, validateComposition gives no error, in tests/mgl/chart_expand_check.cpp (written, not run)

## Phase 6: Polish

- [X] T013 Register core.chart_expand in tests/mgl/CMakeLists.txt and add order_sites.tsv rows for new std::sort uses in tests/core_standalone/order_sites.tsv
- [X] T014 Compile mg_core_mgl and chart_expand_check through cmake/build_token.cmake (-j 8, below normal, --target only) (done 2026-12-14: exit 0 after one C4244 fix; logs build/c3571-b1.log, build/c3571-b2.log)

## Dependencies

T001, T002 first; T003-T007 in order; US2 after T003; US3 after T006; T013-T014 last. Same files, so little runs in parallel.

## Implementation Strategy

US1 (byte rebuild) is the MVP; US2 refines timing already needed by funk; US3 feeds MG-3573.

## Implementation notes (2026-12-14)

- Writer and expansion compiled; tests written and compiled, not run (BUILD-1000). Byte equality with the delivered
  files is measured by core.chart_expand in the full run and by `studio chart parity` over the corpus (MG-3574).
- Builder stops (exceptions the builder does not catch) become chart.expand.builder_stopped, a reader stop
  chart.expand.reader_stopped; derived and layered notes carry motifId "chart:derived".

## Phase 7: Convergence

- [X] T015 Report the timing rules on every built song (BuiltSong::timingRules = kTimingRules in include/midigenesis/mgl/chart.h, checked in tests/mgl/chart_expand_check.cpp) per FR-010 (partial)
