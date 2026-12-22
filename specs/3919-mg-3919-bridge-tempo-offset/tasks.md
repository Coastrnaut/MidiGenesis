# Tasks: The bridge keeps its tempo change after a template (MG-3919)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test.md, quickstart.md in this folder
**Tests**: the feature is its test (`backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl`)

## Phase 1: Setup

- [ ] T001 In tests/core_standalone/template_tempo_check.cpp, change `MG_TEST_MAIN(template_tempo_check)` to `MG_TEST_MAIN_ARGS(template_tempo_check, int argc, char** argv)`; with no argument run the MG-1585 checks unchanged (same output, FR-004)

## Phase 2: User Story 1 - The bridge keeps its tempo change (P1)

**Goal**: the placed bridge has its tempo changes at the source offsets.
**Independent Test**: `template_tempo_check bridge`.

- [ ] T002 [US1] Add the `bridge` case in tests/core_standalone/template_tempo_check.cpp: a song with intro 0-3, verse 4-7, bridge (type `bridge`) 8-11 at 100 BPM, 84 BPM at bar index 8 + 2 beats, 100 BPM at bar index 11; template intro 4, verse 4, verse2 4, bridge 4, verse3 4; a check function of a TimeMap and the expected list "(0, 100), (12*1920 + 2*480, 84), (15*1920, 100)", reading `bpmAt` at each tick and one tick before it, "BPM within 0.01"; the placed bridge's source label is `bridge`; the source map unchanged; the planted `absolute-tick` copy (the two bridge changes moved back to 8*1920 + 960 and 11*1920) refused; a song without tempo changes keeps one point; print `template_tempo_check bridge: OK`
- [ ] T003 [US1] Register `backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl` in tests/core/CMakeLists.txt (`mg_core_tests template_tempo_check bridge`, PASS "template_tempo_check bridge: OK", TIMEOUT 120) and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: Polish

- [ ] T004 Build mg_core_tests and run `^backlog\.cap_0(211\.ac02|501\.ac05)_` and `template|arrange`; if the bridge case fails, fix src/arrange/templates.cpp keeping the MG-1585 test green, and record the outcome in tasks.md notes

## Dependencies

T001 -> T002 -> T003 -> T004.

## Implementation Strategy

One small test change; product code only if T004 finds a gap.
