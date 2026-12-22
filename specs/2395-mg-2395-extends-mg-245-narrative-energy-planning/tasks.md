---
description: "Task list for MG-2395 planned energy changes, section register, mixed chord articulation"
---

# Tasks: MG-2395 Planned energy changes, section register, mixed chord articulation (extends MG-245)

**Input**: `specs/2395-mg-2395-extends-mg-245-narrative-energy-planning/` (plan.md, spec.md, data-model.md, contracts/energy-changes.md)

**Tests**: requested (backlog.r8_122.ac01..ac03; ac04 not built, needs research ruling).

**Feature CTest regex**: `^backlog\.r8_122\.ac0[1-3]$`

**Regression regex**: `^(cli\.analyze|core\.musicxml_|export\.musicxml_xsd|backlog\.cap_0144\.|backlog\.cap_0166\.)`

**Planted faults** (`MG2395_PLANT=acNN`, check program only): ac01 planned change forced to 0; ac02 register rows empty; ac03 articulation written on the first chord note only.

## Phase 1: Setup

- [ ] T001 Create `tests/analysis/mg2395_energy_check.cpp` (cases ac01..ac03, "mg2395 acNN: OK", plant switch) and register `backlog.r8_122.ac01..ac03` in `tests/analysis/CMakeLists.txt` next to line 129 (`mg_test_program(mg_core_tests ...)`, PASS_REGULAR_EXPRESSION, TIMEOUT 300)

## Phase 2: User Story 1 - planned energy change (P1)

- [ ] T002 [US1] Add `include/midigenesis/analysis/energy_changes.h` and `src/analysis/energy_changes.cpp`: `sectionEnergies` (declared sections in start order; e = (d / max d + mean velocity / 127 + active tracks / tracks with notes) / 3; nullopt for a silent section) and `energyChanges` (planned = to.energy - from.energy; measured and difference null when unknown); add the source to the mg_core source list; do not edit `src/analysis/metric_song.cpp`
- [ ] T003 [US1] `src/cli/main.cpp`: add flag `energy-changes` to the `analyze` entry (line 155); in `cmdAnalyze` add `out["energy_changes"]` (values rounded to 3 decimals, empty array for fewer than two sections) only when the flag is set
- [ ] T004 [US1] Case ac01: verse 0.4 / chorus 0.8 / verse 0.4 fixture with only the first lift realised -> 2 boundaries, planned +0.4 and -0.4, second measured change >= 0 (missed drop shown); silent section -> null; all sections at 0.5 -> every planned change 0 and the view says the plan is flat; normalising `sectionEnergies` reproduces the `song.energy_curve_fit` raw value; 200-bar 12-section timing < 100 ms (SC-007)

## Phase 3: User Story 2 - section register (P2)

- [ ] T005 [P] [US2] `include/midigenesis/analysis/section_texture.h` and `src/analysis/section_texture.cpp`: add `SectionRegister` (lowest, highest, mean or none; change none when either mean is none; raised = label lower-cased starts with "chorus" and change > 0), `sectionRegister(song)` and `sectionRegisterText(rows)` per contracts/energy-changes.md; existing functions unchanged
- [ ] T006 [US2] Case ac02: chorus 5 semitones above the verse -> "register raised (+5.0)" on the chorus only; drum-only section -> "register none" and no change for the next section

## Phase 4: User Story 3 - mixed chord articulation (P2)

- [ ] T007 [P] [US3] `src/export/package.cpp`: `Layer` (line 491) gains `arts` (one articulation per pitch, same order after the pitch sort at lines 508-512); `emitNotes` (line 581) writes each note's own mark when the layer's marks differ, else only on `k == 0` as today (lines 614-619)
- [ ] T008 [US3] Case ac03: staccato + accent chord exports a mark on each note; reading back with `src/export/musicxml_import.cpp` gives both and no "articulation" loss; a uniform-articulation chord song exports byte-identically to a stored copy made before the change

## Phase 5: Polish

- [ ] T009 Run the regression regex and confirm byte-identity (analyze without the flag, texture text, score export)
- [ ] T010 Build each planted fault, confirm its case fails, record in `specs/2395-mg-2395-extends-mg-245-narrative-energy-planning/evidence/results.md`; note ac04 as not built (needs research ruling)
- [ ] T011 Targeted tests per cycle-time rule 2: feature regex, regression regex, CLI suite (`^cli\.`) because `src/cli` changed, `^governance\.interface_index$`

## Dependencies

T001 -> US1 (T002-T004), US2 (T005-T006) and US3 (T007-T008) are independent of each other -> T009-T011.

## Parallel examples

T002, T005 and T007 touch disjoint files.

## Implementation strategy

If split as proposed, each story ships alone (MG-2395a US1, MG-2395b US2, MG-2395c US3) with its own case; otherwise US1 first.
