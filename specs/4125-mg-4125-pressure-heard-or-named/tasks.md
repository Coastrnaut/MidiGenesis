# Tasks: The sound library plays pressure or says that it can't (MG-4125)

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder.
**Tests**: required (every acceptance criterion has a test on the person's way with a planted fault).
Written only on this branch: no build or test run by the author; the shared second build runs them.

Test regex: `^(core\.fluidsynth_standalone|test_fluidsynth_backend|test_fluidsynth_loader|test_instrument_preview|fluidsynth\.tool_selftest|qt\.fluidsynth\.pressure_is_heard|cli\.analyze_expression|backlog\.cap_0103\.ac01_express_pressure_mpe_mgl|test_render_evidence|listen\..*|core\.soundfont_record|audio\.shared_channel_programs|backlog\.cap_0061\..*|qt\.fluidsynth\..*|governance\.r6_test_honesty)$` (new configure needed: new CTest entries).

Planted faults:
- PF-1 (FR-001, FR-002): the player that skips pressure, as today (`default: break`).
- PF-2 (FR-003): a table that treats the pressure calls as optional and accepts a library without them.
- PF-3 (FR-005): the `analyze` output without the `expression` entry.
- PF-4 (FR-004): a player that also sends a pressure for a song without any (fluidsynth_check.cpp).
- PF-5 (AC-3): the plain-song check given an output that has `expression` (analyze_expression.cmake).

## Phase 1: Setup

- [X] T001 Read the fault again at the branch tip and try to refute it (src/export/fluidsynth.cpp:378-383; tests/ searched for `mpeZones`); note the result in research.md

## Phase 2: Foundational

- [X] T002 Add `channelPressure(synth, chan, val)` and `keyPressure(synth, chan, key, val)` to FluidApi in include/midigenesis/export/fluidsynth.h, as required entries in requiredFluidSymbols, bindFluidApi and FluidApi::missing() in src/export/fluidsynth.cpp (`fluid_synth_channel_pressure`, `fluid_synth_key_pressure`)
- [X] T003 [P] Add both calls to the in-process table in tests/core_standalone/fluid_mock.h, recording channel, key, value and the frame written so far
- [X] T004 [P] Add both calls to the stand-in library tests/tools/fake_fluidsynth.cpp: level factor (1 + value) / 128 per channel and per (channel, key), reset at a new synth; the existing variants (INCOMPLETE, OLD) stay

## Phase 3: User Story 1 - Pressure is heard (P1)

**Goal**: channel and key pressure of heard tracks reach the synthesiser at their time on their track's channel.
**Independent test**: `qt.fluidsynth.pressure_is_heard` through the Studio's loader with the stand-in library.

- [X] T005 [US1] In FluidSynthBackend::render (src/export/fluidsynth.cpp), queue ChannelPressure as kind 5 (value `b`, clamped 0..127) and PolyPressure as kind 6 (key `a`, value `b`, both clamped) on `channels[i]`, ranked with the controls; send them with api.channelPressure / api.keyPressure; update the Ev comment
- [X] T006 [US1] Core case in tests/core_standalone/fluidsynth_check.cpp: a song with channel pressure 0 at bar 2 and key pressure on a held key reaches the mock with the right channel, key, value and frame, also for a track moved to a channel of its own (MG-3544) and not for a muted track, and also from a heard track without notes; the planted player PF-1 (a copy of the old switch) makes 0 calls; a song without pressure makes 0 pressure calls and the same other calls (FR-004)
- [X] T007 [US1] Core case in the same file: the table without either pressure call is refused by missing() naming `fluid_synth_channel_pressure` / `fluid_synth_key_pressure`; PF-2 (a missing() that skips them) accepts it and the test shows the difference; the Studio's announced fallback for a refused library is the shared path already tested by everyFallbackCauseHasItsOwnReason
- [X] T008 [US1] Qt test `pressureIsHeard` in tests/qt/test_fluidsynth_loader.cpp: resolveBackend with MG_FAKE_FLUIDSYNTH and an approved test SoundFont; bar-2 RMS (after its first 10 ms) at least 6 dB below bar 1 and below the song without pressure; PF-1 on this path is the song with its pressure events taken out (what today's player plays) and the real render must differ from it by at least 6 dB in bar 2; a second song with key pressure 0 on its held key drops the same way; register `qt.fluidsynth.pressure_is_heard` in tests/fluidsynth/CMakeLists.txt beside qt.fluidsynth.non_ascii_soundfont_path (RUN_SERIAL, offscreen environment)
- [X] T009 [US1] Keep tests/unit/test_fluidsynth_backend.cpp:67-72 true (the required count only grows) and read every user of FluidApi (grep `FluidApi`, `bindFluidApi`, `requiredFluidSymbols`) for code that lists the entries by hand

## Phase 4: User Story 2 - analyze shows the expression counts (P1)

**Goal**: `midigenesis analyze` is tested on the guide's MPE example and a plain song.
**Independent test**: `cli.analyze_expression`.

- [X] T010 [US2] First run the gated base programs once on the guide's example (project and `.mid`) and record the output in research.md; then tests/cli/analyze_expression.cmake: write the guide's example (docs/mgl/README.md "Pressure and MPE") to WORK, `mgl compile --out plan.mid --project plan.mgproj`, `analyze plan.mgproj` and `analyze plan.mid`; read `expression` with string(JSON): channelPressure 3, polyPressure 0, one zone {channel 1, voices 2, notes 2, bends 2, timbre 1, pressure 3}; a plain song has no `expression`; PF-3 removes `expression` from the real output and the same checks must fail; register `cli.analyze_expression` in tests/cli/CMakeLists.txt

## Phase 5: Polish

- [X] T011 [P] docs/mgl/README.md "Pressure and MPE": the FluidSynth sound plays pressure; the oscillator plays notes only; the example block stays byte for byte (mgl_pressure_check reads it)
- [X] T012 Converge table (each FR, SC and AC with file:line or the test, or the gap) (done: the table "Item | Where | Test (planted fault)" is in this file, from line 64)
- [X] T013 Run the regex above on the second shared build (`ctest -N` first) and record the result (done: the 24 tests the regex names in the full test list passed in the combined build of 04e0c32c4d (integ/round3-small), C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)

## Dependencies

T002 before T003-T008; T005 before T006-T008; US2 (T010) is independent of US1. T011 any time.

## Implementation strategy

US1 first (the fault the person hears), then US2, then polish. One commit per step.

## Phase 6: Convergence

- [X] T014 Add a stand-in variant without the two pressure calls (MG_FAKE_NO_PRESSURE in tests/tools/fake_fluidsynth.cpp, target fake_fluidsynth_no_pressure in tests/fluidsynth/CMakeLists.txt) and check in tests/qt/test_fluidsynth_loader.cpp loadRefusals and everyFallbackCauseHasItsOwnReason that the Studio's loader refuses it with fluidsynth.entry_points_missing naming both calls, and that the announced fallback has that code, per FR-003 / US1/AC4 (partial); also `studio listen packet` with that library (tests/cli/studio/listen/listen_cli.cmake, input FAKE_NO_PRESSURE from listen.cmake)

### Converge table (written only; the tests run on the second shared build, T013)

| Item | Where | Test (planted fault) |
|------|-------|----------------------|
| FR-001 channel pressure sent | src/export/fluidsynth.cpp:389, :430; channel `channels[i]` :384 | core.fluidsynth_standalone fluidsynth_check.cpp:112, :114-116 (PF-1 :121); qt.fluidsynth.pressure_is_heard test_fluidsynth_loader.cpp:407-408 (PF-1 :411) |
| FR-002 key pressure sent | src/export/fluidsynth.cpp:390, :431 | fluidsynth_check.cpp:113 (PF-1 :121); test_fluidsynth_loader.cpp:407-408 (key), :413 (other key) |
| FR-003 library without the calls refused by name | include/midigenesis/export/fluidsynth.h:36-37; src/export/fluidsynth.cpp:29-30, :58-59, :68; loader message src/qt/fluidsynth_loader.cpp:90-94; listen packet src/cli_ws/studio_host.cpp:608-611 | fluidsynth_check.cpp:142-149 (PF-2 :148); Studio loader test_fluidsynth_loader.cpp loadRefusals (noPressure) and everyFallbackCauseHasItsOwnReason (NO_PRESSURE case); listen packet listen_cli.cmake (fs_nopressure.json) |
| FR-004 no change without pressure | pressure only adds kinds 5/6 (fluidsynth.cpp:389-390); shared-channel rule changes only when two tracks set different pressure (:177, :190) | fluidsynth_check.cpp:128 (same other calls; PF-4 :129-134), :137 (deterministic); test_fluidsynth_loader.cpp:409 (bar 1 as before) |
| FR-005 analyze tested | src/cli/main.cpp:1052-1053 (unchanged) | cli.analyze_expression tests/cli/analyze_expression.cmake:56-75 (counts), :99-112 (plain song, PF-5) |
| FR-006 planted faults | PF-1 withoutPressure fluidsynth_check.cpp; PF-2 plantedMissing; PF-4 fluidsynth_check.cpp:129-134; PF-3 analyze_expression.cmake:90; PF-5 :96-109 | as above |
| SC-001 at least 6 dB, planted within 0.1 dB | stand-in tests/tools/fake_fluidsynth.cpp:32, :100-109, :122 | test_fluidsynth_loader.cpp:407-412 |
| SC-002 exact counts, plain song, PF-3 | analyze_expression.cmake | base run in research.md: OK on fb5dd0b012 |
| SC-003 existing tests unchanged | mock signal unchanged (fluid_mock.h); INCOMPLETE/OLD variants unchanged | T013 regex |
| AC-1 (ledger) pressure reaches the synthesiser | FR-001/FR-002 rows | PF-1 |
| AC-2 (ledger) guide example counts | FR-005 row | PF-3 |
| AC-3 (ledger) plain song has no key | analyze_expression.cmake:99-112 | PF-5; base run |
| Edge: muted, noteless track, moved channel, shared-channel pressure | fluidsynth.cpp:372 (heard), :384, :177/:190 | fluidsynth_check.cpp:111 (5 calls, MUTED absent), :115, :114, :116 |
| Guide | docs/mgl/README.md:382-384 (example block unchanged) | backlog.cap_0103.ac01_express_pressure_mpe_mgl reads the block |
