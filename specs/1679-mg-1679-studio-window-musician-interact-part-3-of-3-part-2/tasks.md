# Tasks: Energy target candidate

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/energy-candidate.md](contracts/energy-candidate.md)
**Tests**: requested by the spec (SC-003).

## Phase 1: Setup

- [ ] T001 Confirm src/arrange/*.cpp, src/gui/*.cpp and tests/gui/test_*.cpp are globbed, so new files need only a reconfigure

## Phase 2: Foundational

- [ ] T002 Declare `EnergyCandidate` (section, label, startBar, endBar, before, after, target, velocityFactor, splits, song, fingerprint) and `makeEnergyCandidate`, `sectionMeasuredEnergy` in include/midigenesis/arrange/energy_candidate.h
- [ ] T003 Implement raw bar energy (onsets / quarters x mean velocity / 127, as the evaluation view) and `sectionMeasuredEnergy` in src/arrange/energy_candidate.cpp

## Phase 3: User Story 1 - candidate with higher measured energy (P1)

**Independent test**: slots `candidateRaisesSection` and `acceptDiscardStale`.

- [ ] T004 [US1] Implement `makeEnergyCandidate` in src/arrange/energy_candidate.cpp: changeable notes = start in [startBar, endBar), track and note unlocked, not covered by a region lock with notes kind; binary-search one velocity factor (cap 127) toward the target with every section bar's raw value <= the source busiest raw value; then split notes at least one eighth long, longest first, while below target and under the cap; require "`after > before`" and empty `orch::lockViolations(source, song)`
- [ ] T005 [US1] Write tests/gui/test_energy_candidate.cpp slot `candidateRaisesSection`: fixture with a quiet unlocked Verse and a busy Chorus; candidate after > before, other sections' measured values unchanged, notes outside the section and on a locked track identical; also a case that needs splits (velocities already 127)
- [ ] T006 [US1] Create src/gui/energy_candidate_box.h/.cpp (`energyCandidateBox`, labels, `energyCandidateAccept`, `energyCandidateDiscard`, accessible names, "reached X of target Y" when short; Accept applies "Energy candidate: <label>" as one undo step or refuses a stale fingerprint; Discard closes)
- [ ] T007 [US1] In src/gui/studio_shell.cpp (own MG-1679 block) connect `EnergyCurvePanel::generationRequested` to make the candidate and show it in one box (a new request replaces the open box; refusals shown in the box)
- [ ] T008 [US1] Write slot `acceptDiscardStale` in tests/gui/test_energy_candidate.cpp: accept adds exactly one undo step and the song equals the candidate; discard adds none; a song edit before accept makes accept refuse with the stale text

## Phase 4: User Story 2 - refusals (P2)

- [ ] T009 [US2] Write slot `refusals` in tests/gui/test_energy_candidate.cpp: not above, no material (all notes on a locked track), locked section, no headroom (single-bar section that is the busiest bar) each give the contract's code and text

## Phase 5: Polish

- [ ] T010 Register `backlog.cap_0242.ac02_energy_target_candidate` = `mg_studio_tests test_energy_candidate candidateRaisesSection acceptDiscardStale refusals` (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen ENVIRONMENT) in tests/qt/CMakeLists.txt
- [ ] T011 Reconfigure, build `mg_studio_tests` through the build token, run `backlog\.cap_0242\.ac02|test_energy_curve` offscreen through the test token; pass

## Dependencies

T001 -> T002 -> T003 -> T004 -> (T005, T006) -> T007 -> T008; T009 after T004; T010 -> T011.

## Implementation strategy

MVP = US1; US2 is the refusal coverage of the same function.
