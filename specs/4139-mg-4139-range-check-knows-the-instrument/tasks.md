# Tasks: The range check judges an instrument by its own range in every role (MG-4139)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/range-check.md
**Tests**: required (FAULT-BRIEF): each AC on the user's way (CLI) with its planted fault, plus a Qt-free check.
**No build or test run now**: one combined build per branch later (lead).

## Phase 1: Setup

- [X] T001 Fixture plans in tests/fixtures/mgl/mg4139/: cello_bass_e1.mgl (ROLE bass, PROGRAM 42, motif from E1), synth_bass_e1.mgl (PROGRAM 38), lead_120.mgl (passing, lead PROGRAM 120, bass PROGRAM 33), drop_c_bass.mgl (INSTRUMENT drop_c_bass, notes from C1)

## Phase 2: Foundational

- [X] T002 Add `const InstrumentProfile* catalogueInstrumentForProgram(int program)` (first entry of instruments(), then gmRangeInstruments(), skipping drum entries) in include/midigenesis/theory/theory.h and src/theory/voice_counterpoint_instruments.cpp; instrumentForTrack unchanged
- [X] T003 Add `ResolvedInstrument instrumentForRangeCheck(const Composition&, TrackRole, int program)` in include/midigenesis/theory/low_tuning.h and src/theory/low_tuning.cpp: opened synth bass, then tuning, then instrumentForTrack when its source is Program, then catalogueInstrumentForProgram as Program, then the role default
- [X] T004 Add `kRangeCheckVersion = 2`, `struct RangeUse {track, instrument, low, high, source}` ("program", "tuning" or "role_default") and `GateResult::ranges` in include/midigenesis/analysis/analysis.h

## Phase 3: User Story 1 - cello in the bass role (P1)

- [X] T005 [US1] rangeReasons uses instrumentForRangeCheck and returns the RangeUse; hardGate appends one per range-checked track in src/analysis/analysis.cpp
- [X] T006 [US1] Check case ac01 in tests/core_standalone/mg4139_range_check_check.cpp: cello bass E1 fails naming "cello range C2..E5 (36..76, from PROGRAM 42)"; synth bass E1 passes; programs 32..39 keep their own range; planted fault: today's lookup (instrumentInSong) passes the cello
- [X] T007 [US1] CLI case in tests/cli/mg4139_range_check.cmake: `mgl compile cello_bass_e1.mgl --project` prints the gate line and the cello reason; `analyze` of the project gives hardGatePassed false; synth bass plan passes; planted fault: a gate output without the cello reason is refused

## Phase 4: User Story 2 - range used named on a pass (P1)

- [X] T008 [US2] analyze writes `hardGateRangeCheck` {tracks, version} with `--gate-ranges` or when a range check fails, in src/cli/main.cpp
- [X] T009 [US2] Check case ac02: lead program 120 listed as synth_lead 36..96 role_default; catalogued tracks listed as program; drums not listed; planted fault: a listing that drops passing tracks
- [X] T010 [US2] CLI case: `analyze --gate-ranges` of the lead_120 project lists LEAD with "role_default" and BASS with "program"; without the flag no listing; the cello project lists the ranges unasked; planted fault: an output with no listing for a flagged passing song is refused

## Phase 5: User Story 3 - tuned and opened songs (P1)

- [X] T011 [US3] Check case ac03: drop C bass at C1 passes with source tuning; an opened song (source smf-import) with a synth bass at B0 passes, listed with low 23; planted fault: the lookup without the tuning step fails the drop C bass
- [X] T012 [US3] CLI case: drop_c_bass project listed with "tuning"; synth_bass_e1 compiled to MIDI and analysed from the .mid is listed with low 23

## Phase 6: User Story 4 - version named, notes unchanged (P1)

- [X] T013 [US4] mgl compile gate line names the version in src/cli/mgl_cli.cpp: `gate: fail (N reason[s], range check 2)`
- [X] T014 [US4] Check case ac04: hardGate result version is 2 for a passing and a failing song; the composer's lookup (instrumentInSong) still gives synth_bass for the cello bass (FR-005); planted fault: version left at 1
- [X] T015 [US4] CLI case: every listing of the ranges carries version 2; the 21 plans of tests/fixtures/mgl/mg4137/base-hashes.tsv compile to the recorded exit codes and hashes; planted fault: a changed hash is caught
- [X] T016 [US4] Dropped (lead ruling 2026-12-22): the protected analyze reference outputs stay unchanged because the block needs `--gate-ranges` or a failed range check

## Phase 7: Polish

- [X] T017 Register mg4139_range_check_check (ac01..ac04) and cli.mg4139_range_check in tests/mgl/CMakeLists.txt
## Phase 8: Every place names the version (lead ruling 2026-12-22)

- [X] T019 [US4] quality_report.json gives `hardGateRangeCheckVersion` beside `hardGatePassed` in src/export/package.cpp; check case ac05 (a failing and a passing package; planted: the report without the field reads as version 1)
- [X] T020 [US4] MCP `evaluate.gate` gives `range_check_version`; `evolve.search`/`evolve.rank` give `gate_range_check_version`, `evolve.refine` `best_gate_range_check_version`, with their output schemas, in src/mcp/tools/evaluation_tools.cpp and evolution_tools.cpp; new check tests/core_standalone/mg4139_gate_version_mcp_check.cpp (gate, evolve; planted: each answer without the version); core.melody_guards' legacy view strips the two evolve fields
- [X] T021 [US4] `suggest` refusal names the version in src/cli/suggest.cpp; recorded industrial-035.suggest.txt of cli.chart_bytes_mg3527 updated; cli.mg4139_range_check AC-5 (track and note named; planted: the old refusal text)
- [X] T022 [US4] Docs: docs/guides/quickstart.md (quality report field, version 1 without it), docs/mcp/README.md (evaluate.gate, evolve), docs/cli/README.md (suggest refusal)
- [X] T024 [US4] suggest success gives `hard_gate_range_check_version` beside `hard_gate`; 7 recorded success outputs of cli.chart_bytes_mg3527 updated; cli AC-5 success case (planted: the success without the version); ac03 known limit (lead: not the wanted behaviour, a later entry): drop C song with a cello in the bass role keeps the tuned range as before (planted: a changed verdict objects); spec FR-004 names the two places without the version (passing analysis without the flag, S5a critic fact)
- [x] T023 At the build: regenerate tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json and the interface index with the built programs (research.md R6) (gate 4c review 2026-12-25: the goldens match the built programs: cli.r6_toolsafety_audit (census.golden.json), the mcp.stdio* tests (tools.catalog.txt) and governance.interface_index passed in gate 4c (rewritten in 3efd6dfc8a))

- [x] T018 Combined build later: build and run `-R "mg4139|melody_guards|mcp\.stdio|r6_tool_contract_audit|r6_role_subset_census|r6_toolsafety_audit|interface_index|mcp_evaluation|evaluate_adherence|r6_mcp_screen|recipe_tools|gate_reasons|catalogue_ranges|opened_song|mgl_gate|r6_studio_analyze_seeds|chart_bytes_mg3527|s5a"` (gate 4c review 2026-12-25: gate 4c built the Release tree and every test of the product scope matching the regex passed (42 tests, including the 8 mg4139 tests); tests of the regex outside the product scope were not run there)

## Dependencies

T001-T004 first; then US1 (T005-T007); US2-US4 use T005. T017 after the tests. T018 last.

## Parallel

T006, T009, T011, T014 share one file (sequential). T007/T010/T012/T015 share the CLI script (sequential). T002 and T004 touch different files [P].

## Strategy

US1 is the fault; US2-US4 make the verdict readable and keep everything else the same. All stories are P1 and land together.

## Phase 6: Outside converge (research, 2026-12-25, d451 outside-converge-10 FR-001 PARTIAL)

- [X] T025 [US1] The lint's gate range follows the range check: add `ResolvedInstrument instrumentForRangeCheck(const LowTuning* tuning, TrackRole role, int program)` (tuning, then instrumentForTrack when its source is Program, then catalogueInstrumentForProgram as Program, then the role default) in include/midigenesis/theory/low_tuning.h and src/theory/low_tuning.cpp; the song overload calls it after the opened synth bass (same verdicts); gateRange in src/mgl/lint.cpp (lint.range.role_gate, "the range the hard gate checks") calls it instead of instrumentForTrack, so a cello in the bass role is linted against cello C2..E5, not synth bass E1..G4
- [X] T026 [US1] Check case ac06 in tests/core_standalone/mg4139_range_check_check.cpp, registered in tests/mgl/CMakeLists.txt: lintPlan of a synthetic plan with ROLE bass, PROGRAM 42 and a theme E1..D2 gives lint.range.role_gate naming "cello" and C2..E5, matching hardGate's range for the compiled track; the same plan with PROGRAM 38 gives no range finding; in-check planted fault: the old lookup (instrumentForTrack) accepts the theme; planted source fault (old call restored in lint.cpp, kept in MidiGenesis-tmp/spec-handover/mg-4139/) turns ac06 red; every lint or chart golden that changes is named (file and line) (2026-12-25: ac06 passed with the 8 other mg4139 tests in the slot Release build; with the old call restored in lint.cpp ac06 failed at "cello.size() == 1 [0]"; plant diff and logs in MidiGenesis-tmp/spec-handover/mg-4139; named golden change: tests/core_standalone/mgl_lint_check.cpp:193 now expects one lint.range.role_gate error for LEAD in docs/lab/songs2/cinematic_first_light_E.mgl line 18 (PROGRAM 60 french_horn, REGISTER D4..D6), the error the hard gate already gives that plan; core.mgl_lint passed)
