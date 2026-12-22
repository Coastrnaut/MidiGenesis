# Tasks: Controller curves survive the MIDI file (MG-3918)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/round-trip-tests.md, quickstart.md in this folder
**Tests**: the feature is its tests (FR-005): `backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu` and `backlog.cap_0501.ac04_keep_imported_cc_curve_export`

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/controller_roundtrip_check.cpp with MG_TEST_MAIN(controller_roundtrip_check) taking the case name (`swell` or `curve`), a round-trip helper (compositionToSmf V3 -> writeSmf -> readSmf -> smfToComposition) and a comparison that prints the first differing event or note (track, index, expected, got)

## Phase 2: User Story 1 - Swells, sustain and note order come back (P1)

**Goal**: every controller event and the note order survive a V3 round trip.
**Independent Test**: `controller_roundtrip_check swell`.

- [ ] T002 [US1] Case `swell` in tests/core_standalone/controller_roundtrip_check.cpp: a canonical track with a controller 11 swell of at least 8 points, sustain pressed and released twice (a release and a press at one tick), a pitch bend and a three-note chord at a controller's tick; compare controls "tick, type, a, b, in stored order" and notes "start, pitch, duration, velocity, sorted by start then pitch", leaving out only the named tick-0 events the export adds from the track's settings; planted fault `order-swapped` (swap the same-tick release and press in a copy) must be refused

## Phase 3: User Story 2 - An imported curve is written back exactly (P1)

**Goal**: an imported dense curve is exported unchanged; an edit changes only its span.
**Independent Test**: `controller_roundtrip_check curve`.

- [ ] T003 [US2] Case `curve` in tests/core_standalone/controller_roundtrip_check.cpp: build an SmfFile with a controller 1 point every 10 ticks over four bars (at least 100 points, two at one tick) and a few notes; import, export, read back, compare the curve; then `applyExpressionEdit(drawEdit(track, controllerLane(1), points, scope token))` over bars 2-3, export, read back: points outside "[first redrawn point, last + 1)" equal the imported ones and the span holds the redrawn points; planted fault `resampled-curve` (keep every other point in a copy) must be refused
- [ ] T004 [US1] [US2] Register the program twice in tests/core/CMakeLists.txt (arguments `swell` and `curve`, PASS "controller_roundtrip_check swell: OK" / "... curve: OK", TIMEOUT 120) and add two sorted rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 4: Polish

- [ ] T005 Build mg_core_tests and run `^backlog\.cap_0501\.ac0[34]_`; if a case fails, fix the writer or reader in src/midi/smf.cpp keeping V1/V2 and the other inputs' bytes, then run the touched-area tests (quickstart.md); record the outcome (gap found or none) in tasks.md notes

## Dependencies

T001 -> T002, T003 (same file, in order) -> T004 -> T005.

## Implementation Strategy

Both cases land together; product code only if T005 finds a gap.
