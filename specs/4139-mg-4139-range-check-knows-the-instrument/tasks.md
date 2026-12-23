# Tasks: The range check judges an instrument by its own range in every role (MG-4139)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/range-check.md
**Tests**: required (FAULT-BRIEF): each AC on the user's way (CLI) with its planted fault, plus a Qt-free check.
**No build or test run now**: one combined build per branch later (lead).

## Phase 1: Setup

- [ ] T001 Fixture plans in tests/fixtures/mgl/mg4139/: cello_bass_e1.mgl (ROLE bass, PROGRAM 42, motif from E1), synth_bass_e1.mgl (PROGRAM 38), lead_120.mgl (passing, lead PROGRAM 120, bass PROGRAM 33), drop_c_bass.mgl (INSTRUMENT drop_c_bass, notes from C1)

## Phase 2: Foundational

- [ ] T002 Add `const InstrumentProfile* catalogueInstrumentForProgram(int program)` (first entry of instruments(), then gmRangeInstruments(), skipping drum entries) in include/midigenesis/theory/theory.h and src/theory/voice_counterpoint_instruments.cpp; instrumentForTrack unchanged
- [ ] T003 Add `ResolvedInstrument instrumentForRangeCheck(const Composition&, TrackRole, int program)` in include/midigenesis/theory/low_tuning.h and src/theory/low_tuning.cpp: opened synth bass, then tuning, then instrumentForTrack when its source is Program, then catalogueInstrumentForProgram as Program, then the role default
- [ ] T004 Add `kRangeCheckVersion = 2`, `struct RangeUse {track, instrument, low, high, source}` ("program", "tuning" or "role_default") and `GateResult::ranges` in include/midigenesis/analysis/analysis.h

## Phase 3: User Story 1 - cello in the bass role (P1)

- [ ] T005 [US1] rangeReasons uses instrumentForRangeCheck and returns the RangeUse; hardGate appends one per range-checked track in src/analysis/analysis.cpp
- [ ] T006 [US1] Check case ac01 in tests/core_standalone/mg4139_range_check_check.cpp: cello bass E1 fails naming "cello range C2..E5 (36..76, from PROGRAM 42)"; synth bass E1 passes; programs 32..39 keep their own range; planted fault: today's lookup (instrumentInSong) passes the cello
- [ ] T007 [US1] CLI case in tests/cli/mg4139_range_check.cmake: `mgl compile cello_bass_e1.mgl --project` prints the gate line and the cello reason; `analyze` of the project gives hardGatePassed false; synth bass plan passes; planted fault: a gate output without the cello reason is refused

## Phase 4: User Story 2 - range used named on a pass (P1)

- [ ] T008 [US2] analyze writes `hardGateRangeCheck` {tracks, version} with `--gate-ranges` or when a range check fails, in src/cli/main.cpp
- [ ] T009 [US2] Check case ac02: lead program 120 listed as synth_lead 36..96 role_default; catalogued tracks listed as program; drums not listed; planted fault: a listing that drops passing tracks
- [ ] T010 [US2] CLI case: `analyze --gate-ranges` of the lead_120 project lists LEAD with "role_default" and BASS with "program"; without the flag no listing; the cello project lists the ranges unasked; planted fault: an output with no listing for a flagged passing song is refused

## Phase 5: User Story 3 - tuned and opened songs (P1)

- [ ] T011 [US3] Check case ac03: drop C bass at C1 passes with source tuning; an opened song (source smf-import) with a synth bass at B0 passes, listed with low 23; planted fault: the lookup without the tuning step fails the drop C bass
- [ ] T012 [US3] CLI case: drop_c_bass project listed with "tuning"; synth_bass_e1 compiled to MIDI and analysed from the .mid is listed with low 23

## Phase 6: User Story 4 - version named, notes unchanged (P1)

- [ ] T013 [US4] mgl compile gate line names the version in src/cli/mgl_cli.cpp: `gate: fail (N reason[s], range check 2)`
- [ ] T014 [US4] Check case ac04: hardGate result version is 2 for a passing and a failing song; the composer's lookup (instrumentInSong) still gives synth_bass for the cello bass (FR-005); planted fault: version left at 1
- [ ] T015 [US4] CLI case: every listing of the ranges carries version 2; the 21 plans of tests/fixtures/mgl/mg4137/base-hashes.tsv compile to the recorded exit codes and hashes; planted fault: a changed hash is caught
- [ ] T016 [US4] Dropped (lead ruling 2026-12-22): the protected analyze reference outputs stay unchanged because the block needs `--gate-ranges` or a failed range check

## Phase 7: Polish

- [ ] T017 Register mg4139_range_check_check (ac01..ac04) and cli.mg4139_range_check in tests/mgl/CMakeLists.txt
- [ ] T018 Combined build later: build and run `-R "mg4139|gate_reasons|catalogue_ranges|opened_song|mgl_gate|r6_studio_analyze_seeds|chart_bytes_mg3527|s5a"`

## Dependencies

T001-T004 first; then US1 (T005-T007); US2-US4 use T005. T017 after the tests. T018 last.

## Parallel

T006, T009, T011, T014 share one file (sequential). T007/T010/T012/T015 share the CLI script (sequential). T002 and T004 touch different files [P].

## Strategy

US1 is the fault; US2-US4 make the verdict readable and keep everything else the same. All stories are P1 and land together.
