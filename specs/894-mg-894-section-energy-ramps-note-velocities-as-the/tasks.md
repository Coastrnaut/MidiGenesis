# Tasks: Section ENERGY ramps note velocities as the MGL grammar says (MG-894)

**Input**: specs/894-mg-894-section-energy-ramps-note-velocities-as-the/ (spec.md, plan.md, research.md, data-model.md, contracts/section-energy-velocity.md, quickstart.md)
**Tests**: requested (acceptance names core.r6_energy_velocity_monotone and cli.r6_energy_velocity_export); written first.

## Phase 1: Setup

- [x] T001 Write the hand-built fixtures tests/fixtures/mgl/energy/grid.mgl.in (one 4-bar section, C major, 100 BPM, 4/4, harmony C | Am | F | G; tracks LEAD contour_arch, LOW bass_octave, KIT drums_rock; `@ENERGY@` placeholder for the section item), tests/fixtures/mgl/energy/ramp.mgl.in (a PHRASE of identical repeated notes tiled over a 4-bar section with `@ENERGY@`) and tests/fixtures/mgl/energy/README.md (hand-built for MG-894; not R6-004 songs)

## Phase 2: Foundational

- [x] T002 Declare `applySectionEnergy(std::vector<Note>&, Tick s0, Tick s1, double a, double b)` in include/midigenesis/mgl/directives.h with the contract comment "v' = clamp(lround(v x (0.6 + 0.4 e) / 0.8), 1, 127), e = clamp(a + (b - a) t, 0, 1), t = clamp((start - s0) / (s1 - s0), 0, 1)" (stub body in src/mgl/directives.cpp that does nothing, so the tests compile and fail first)

## Phase 3: User Story 1 - Higher section energy plays louder (P1)

**Goal**: strictly increasing section and per-track mean velocity over ENERGY 0.0..1.0, core and export.
**Independent test**: core.r6_energy_velocity_monotone grid part; cli.r6_energy_velocity_export.

- [x] T003 [US1] Write tests/core_standalone/r6_energy_velocity_monotone_check.cpp mode `core FIXTURE_DIR`: compile grid.mgl.in at the 11 grid levels (default seed), check section and per-track means strictly increasing, no note at 1 or 127, per-note non-decreasing on LEAD and LOW, and that onsets, durations, pitches, channels and counts equal the ENERGY 0.5 plan; print the means and "r6_energy_velocity_monotone_check: OK"
- [x] T004 [US1] Add mode `smf EXPORT_DIR FIXTURE_DIR` to tests/core_standalone/r6_energy_velocity_monotone_check.cpp: read the 11 exported .mid files with the core MIDI reader, mean of note-on velocities above 0 for the whole file and per MIDI track, each strictly increasing over the grid and equal to the core-compiled section and per-track means (FR-004)
- [x] T005 [US1] Register core.r6_energy_velocity_monotone in tests/core/CMakeLists.txt (mg_test_program r6_energy_velocity_monotone_check, links mg_core)
- [x] T006 [US1] Write tests/cli/r6_energy_velocity_export.cmake: write the 11 grid plans into WORK, run `midigenesis_ws studio export --input PLAN --format mid --out DIR --json` for each (exit 0), then run the check program in `smf` mode; transcript in WORK; pass line "cli.r6_energy_velocity_export: OK"; register cli.r6_energy_velocity_export in tests/cli/CMakeLists.txt
- [x] T007 [US1] Build and run both tests on the stub: they must fail (red)
- [x] T008 [US1] Implement applySectionEnergy in src/mgl/directives.cpp (same g expression as applyEnergyRamp; exact no-op when a == b == 0.5)
- [x] T009 [US1] Replace the MG-637 ramp-only call in src/mgl/compiler.cpp (the one hunk near the ramp call; no seam or theory checker calls) with `if (cell.energyStart) applySectionEnergy(out1.notes, s0, s1, *cell.energyStart, cell.energyEnd.value_or(*cell.energyStart));`

## Phase 4: User Story 2 - ENERGY a TO b ramps across the section (P1)

**Independent test**: core.r6_energy_velocity_monotone ramp part.

- [x] T010 [US2] Add to the `core` mode of tests/core_standalone/r6_energy_velocity_monotone_check.cpp: ramp.mgl.in with `ENERGY 0.1 TO 0.9` (non-decreasing note to note, last bar mean > first bar mean), `ENERGY 0.9 TO 0.1` (non-increasing, last < first), and the first note of `ENERGY 0.2 TO 0.8` equal to the first note of a constant `ENERGY 0.2`

## Phase 5: User Story 3 - Neutral plans keep their bytes (P1)

**Independent test**: core.r6_energy_velocity_monotone neutral part; full Release suite.

- [x] T011 [US3] Before T008/T009 take effect, record the composition hashes of grid.mgl.in without ENERGY, with `ENERGY 0.5` and with `ENERGY 0.5 TO 0.8` (built from main's code) and pin them in tests/core_standalone/r6_energy_velocity_monotone_check.cpp; the check asserts the three hashes stay equal after the change and that no-ENERGY equals ENERGY 0.5
- [x] T012 [US3] Update the MG-653 scenario in tests/core_standalone/r6_energy_response_check.cpp: section ENERGY 0.1 vs 0.4 without opt-in now has identical drum onsets and keys and different velocities (comment "MG-894: section ENERGY velocity factor")
- [x] T013 [US3] Run the full Release ctest; for every pin or golden changed by velocities, update it (determinism pins: new version entry, never in place; goldens: regenerate) and list it in specs/894-mg-894-section-energy-ramps-note-velocities-as-the/implementation-notes.md (file, kind, old, new, note "MG-894: section ENERGY velocity factor"); an R6-004-input test is updated by value only and reported

## Phase 6: User Story 4 - Grammar text and behaviour agree (P2)

- [x] T014 [P] [US4] Rewrite the ENERGY sentence of the SECTION paragraph in docs/mgl/grammar.md: factor (0.6 + 0.4 e) / 0.8, 0.5 neutral (0.75 at 0, 1.25 at 1), linear interpolation by onset for `ENERGY a TO b`, single ENERGY = constant ramp, every note of the section, TENSION dynamics first, rounded and kept within 1..127, drums keep their pattern response
- [x] T015 [P] [US4] Update the `section.energy` and `section.energy_to` descriptions in src/mgl/coverage.cpp; regenerate any generated coverage page or golden that carries them
- [x] T016 [US4] Add to the `core` mode: factor values 0.75 / 1 / 1.25 at energy 0 / 0.5 / 1 on a velocity-80 note (60 / 80 / 100)

## Phase 7: Polish

- [x] T017 Write specs/894-mg-894-section-energy-ramps-note-velocities-as-the/implementation-notes.md (root cause, design, hash change table, test results, reversible decisions)
- [x] T018 Run `ctest --preset agent-ninja-release -R "^(core\.r6_energy_velocity_monotone|cli\.r6_energy_velocity_export|core\.r6_energy_response|core\.mgl_directives)$"` and the governance|docs subset; all pass

## Dependencies

T001 → T002 → T003..T006, T010, T011, T016 (tests) → T007 (red) → T008 → T009 → T012, T013 → T014..T015 → T017 → T018. T011 must record hashes before T008/T009 change behaviour. US1, US2, US3 share the check program (one file), so their test tasks are sequential; T014 and T015 are parallel.

## Implementation strategy

MVP = US1 (the dead-zone fix with its two tests); US2 and US3 come with the same code change; US4 is text. One branch, commit after each phase.

## Divergence note (T013, lead decision (b), reversible)

The four R6-004-derived determinism sets were versioned instead of re-pinned in place: tests/r6/transforms/labels,
tests/r6/faults, tests/r6/metamorphic/levels and tests/r6/mgl/versions stay byte-identical as version 1; version 2
lives in sibling `-v2` directories with a `<set>-v2.version.json` record each. The tests of current behaviour read
version 2; E43 (scripts/experiments/e43/analysis.py) and mgl_grammar_diff stay on version 1 (E43 reports stratum M
not_estimable: level_set_mismatch on MG-894 builds, research ruling). Mapping and readers: implementation-notes.md,
"Versioned sets". MGL corpus and pre-repair pins: `midi_sha256_v2` + `pin_change_v2` beside `midi_sha256`.
