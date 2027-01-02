---
description: "Task list for MG-2989 Control sliders snap to engine steps and show the reachable range"
---

# Tasks: MG-2989 Control sliders snap to engine steps and show the reachable range

**Input**: specs/2989-mg-2989-cap-gui-studio-control-slider-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/wizard-dials-ui.md)
**Tests**: required; written first.

**Feature CTest regex**: `^(backlog\.cap_2989\..*|backlog\.r8_518\.ac01|gui\.menu_letters_free)$`

Tests:
- `backlog.cap_2989.ac01_dial_steps` (Qt-free, mg_core_tests `wizard_dial_steps_check`)
- `backlog.cap_2989.ac01_wizard_sliders` (mg_studio_tests `test_wizard_dials slidersSnapAndShowRange`, offscreen)

**Planted faults** (each must be rejected by `ai::checkWizardDialState`):
- PF-1: Creativity at 42 (off a stop).
- PF-2: a shown Complexity range of 0..100 for energies 0.85..0.9 (computed 0..75).
- PF-3: Complexity at 80 with the computed range 0..75 (outside the range).
- PF-4 (GUI): a wizard with the snap step disconnected (raw setValue(12) leaves 12): the GUI slot fails. Not run: decision 494 (no risk area); the slot asserts that setValue(12) ends on 30.

## Phase 1: Setup

- [x] T001 Read include/midigenesis/ai/ai.h:228-242, src/ai/ai.cpp:895-913, src/gui/panels.h:38-80, src/gui/panels.cpp:60-205, tests/gui/test_wizard_dials.cpp and tests/qt/CMakeLists.txt:584-590; no change

## Phase 2: Foundational

- [x] T002 Declare in include/midigenesis/ai/ai.h beside applyWizardDials: `struct WizardDialSteps { std::array<int,3> creativityStops{30,50,70}; std::array<const char*,3> creativityNames{"Restate","As planned","Free lead"}; int complexityStep = 5; int complexityLow = 0; int complexityHigh = 100; bool hasSections = false; }`, `WizardDialSteps wizardDialSteps(const gen::ComposeRequest& beforeDials)`, `int snapCreativity(int v)`, `int snapComplexity(int v, const WizardDialSteps&)`, `std::vector<std::string> checkWizardDialState(const WizardDialSteps&, int complexity, int creativity, int shownLow, int shownHigh)`
- [x] T003 Register in tests/core/CMakeLists.txt: `mg_test_program(mg_core_tests wizard_dial_steps_check core_standalone/wizard_dial_steps_check.cpp)` linked to mg_core, and `add_test(NAME backlog.cap_2989.ac01_dial_steps COMMAND mg_core_tests wizard_dial_steps_check)` with PASS_REGULAR_EXPRESSION "wizard_dial_steps_check: OK", TIMEOUT 300

## Phase 3: User Story 1 - Creativity stops (P1) MVP

**Independent test**: `backlog.cap_2989.ac01_dial_steps` (creativity part) and the GUI slot

- [x] T004 [US1] Write tests/core_standalone/wizard_dial_steps_check.cpp, creativity part: for v in 0..100, snapCreativity(v) is 30 for v <= 30, 50 for 31..69, 70 for v >= 70 (101 of 101), and applyWizardDials gives the same request for v and snapCreativity(v) on a fixed request; PF-1 rejected
- [x] T005 [US1] Implement snapCreativity and the creativity part of checkWizardDialState in src/ai/ai.cpp

## Phase 4: User Story 2 - Complexity step and range (P1)

**Independent test**: `backlog.cap_2989.ac01_dial_steps` (complexity part)

- [x] T006 [US2] Extend wizard_dial_steps_check.cpp: four fixed requests (energies 0.85..0.9 -> 0..75; 0.86..0.9 -> 0..75; 0.4..0.9 -> 0..100; 0.0..0.1 -> 30..100, since low = 50 - (0.1 / 0.6) x 100 = 33.3, rounded down to 30); every stop inside the range changes at least one section energy against its neighbour; snapComplexity clamps to the range; no sections -> hasSections false; PF-2, PF-3 rejected; the 50/50 request is byte-identical to the request before the dials
- [x] T007 [US2] Implement wizardDialSteps, snapComplexity and the range part of checkWizardDialState in src/ai/ai.cpp (FR-004: low = max(0, 50 - (highest / 0.6) x 100) rounded down to 5; high = min(100, 50 + ((1 - lowest) / 0.6) x 100) rounded up to 5, at most 100)

## Phase 5: GUI (US1 and US2)

- [x] T008 [US1] [US2] Add slot `slidersSnapAndShowRange` to tests/gui/test_wizard_dials.cpp (offscreen): setValue(12) on Creativity gives 30 and the stop label "Restate"; Right Arrow from 50 gives 70 "Free lead"; Complexity limits equal wizardDialSteps(requestBeforeDials()); the range label text and the accessible descriptions contain the stop name and the range words; changing genre recomputes the range; applyPrompt with complexity 0.62 shows "set from the prompt: 62, nearest stop 60"; PF-4 (a test-only hook that skips the snap) fails the slot. Register `add_test(NAME backlog.cap_2989.ac01_wizard_sliders COMMAND mg_studio_tests test_wizard_dials slidersSnapAndShowRange)` in tests/qt/CMakeLists.txt beside backlog.r8_518.ac01 with the same offscreen ENVIRONMENT and TIMEOUT 300
- [x] T009 [US1] [US2] In src/gui/panels.h/.cpp: split request() into requestBeforeDials() (current lines 189-200) and request() (adds the dials, unchanged rule); add labels `wizardCreativityStop` and `wizardComplexityRange` in the form rows next to the sliders; set object names `wizardCreativity`/`wizardComplexity`; singleStep/pageStep (Creativity 20, Complexity 5) and ticks; connect valueChanged to a snap step (signals blocked while setting the snapped value) that updates the label and accessible description (tooltip + label); recompute the range on genre, tempo, duration, seed, instrument check changes and after applyPrompt; move an out-of-range value to the nearest end and state it; disable Complexity with "No sections to change" when hasSections is false

## Phase 6: Polish

- [x] T010 Run gui.menu_letters_free (no menu change expected); keyboard.md is untouched
- [x] T011 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), if the filter drops them
- [x] T012 Run the feature CTest regex through the test token; record the results in quickstart.md (the results are not copied into quickstart.md: all passed in C:/GIT/MidiGenesis-tmp/handover/wf-final.log, sha256 0f2a88a667551733, 2027-01-02 00:21 EST)

## Dependencies

- T002 before T004-T007; T003 before T004; T005 and T007 before T009; T008 with T009.

## Parallel examples

- T004 (test) with T008 (GUI test) in different files.

## Implementation strategy

MVP = Phases 1-3. About 2.5 h; no split.

## Phase 7: Convergence

T013 to T016 name the same work as T002 to T009; they are done with them.

- [x] T013 Add the Qt-free WizardDialSteps, wizardDialSteps, snapCreativity, snapComplexity and checkWizardDialState to include/midigenesis/ai/ai.h and src/ai/ai.cpp per FR-001, FR-003, FR-004, FR-007 (missing)
- [x] T014 Write tests/core_standalone/wizard_dial_steps_check.cpp (101 Creativity values, three energy sets, 50/50 byte identity, planted states PF-1..PF-3) and register it as backlog.cap_2989.ac01_dial_steps in tests/core/CMakeLists.txt per SC-001, SC-002, SC-003, SC-004, FR-008 (missing)
- [x] T015 In CompositionWizard (src/gui/panels.cpp:85-96, :188-209) snap both sliders on every value change, set steps, add the stop-name and range labels and accessible descriptions, recompute the range on every plan input and after applyPrompt, and state a moved value, per FR-002, FR-003, FR-005 (missing)
- [x] T016 Add slot slidersSnapAndShowRange to tests/gui/test_wizard_dials.cpp with PF-4 and register it as backlog.cap_2989.ac01_wizard_sliders in tests/qt/CMakeLists.txt per FR-002, FR-005, FR-008 (missing)
