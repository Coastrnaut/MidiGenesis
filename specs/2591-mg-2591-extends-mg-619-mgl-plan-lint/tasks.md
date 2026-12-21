# Tasks: Realised register collisions per section and lint purity (MG-2591)

**Input**: `specs/2591-mg-2591-extends-mg-619-mgl-plan-lint/` (spec.md, plan.md, data-model.md, contracts/registers-sections.md)

## Phase 1: Setup

- [ ] T001 Confirm the slot is configured (windows-msvc-ninja) and the targets midigenesis, register_planner_check, mgl_lint_check and r6_mcp_registers_bounds_check build in build/windows-msvc-ninja/Release

## Phase 2: Foundational

- [ ] T002 Add `SectionPairCollision {a, b, notes}`, `SectionCollisions {section, pitchedNotes, collidingNotes, rate, pairs}` and `SectionBreakdown {sections, outsideSections}` plus `registerCollisionsBySection(const Composition&)` to include/midigenesis/arrange/register_planner.h ("pairs ... notes > 0; ordered by notes desc, then a, b; at most 64")
- [ ] T003 Implement `registerCollisionsBySection` in src/arrange/register_planner.cpp from `buildMasks` with zero shift: a note's section is the one whose [barToTick(startBar), barToTick(startBar + bars)) holds its start, else `outsideSections`; invariant sum + outside == registerCollisions(c).collidingNotes

## Phase 3: User Story 1 - See where register collisions happen (P1)

**Independent test**: `core.register_planner` and `cli.mgl_registers_sections` on the crowded fixture.

- [ ] T004 [US1] Add `sectionsBefore`, `sectionsAfter`, `outsideSectionsBefore`, `outsideSectionsAfter` to `RegisterPlan` in include/midigenesis/mgl/register_plan.h and fill them in `planRegisters` (src/mgl/register_plan.cpp) from the first seed's current composition and the chosen layout's composition
- [ ] T005 [US1] Emit the four fields in `registerPlanJson` and the `section` / `section after` text lines (at most 3 pairs, after lines only when changed) in `formatRegisterPlan` in src/mgl/register_plan.cpp
- [ ] T006 [US1] Add the four optional properties to `registersOutputSchema()` in src/mcp/tools/mgl_tools.cpp (sections arrays maxItems 16384, above the most sections a 262144-character source can hold, pairs maxItems 64; not in `required`)
- [ ] T007 [US1] Extend tests/core_standalone/register_planner_check.cpp: on every compiling fixture sums equal song totals before and after (SC-001); planted two-section plan with one pitched part in its second section reports 0 there and > 0 in the first (SC-002); pair sums per pair equal song pair totals; every pre-existing assertion of the file stays unchanged and passes, and when the layout is unchanged sectionsAfter equals sectionsBefore (SC-003, FR-004)
- [ ] T008 [US1] Add `cli.mgl_registers_sections` in tests/register_planner.cmake (PASS regex on a `section VERSE notes=` line) and a sorted row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate core filter drops it
- [ ] T009 [US1] Confirm `unit.mcp_mgl_registers_bounds` still passes (MCP output validates against the strict schema)

## Phase 4: User Story 2 - Lint is a pure function (P2)

**Independent test**: `core.mgl_lint_purity`.

- [ ] T010 [US2] Write tests/mgl/lint_purity_check.cpp: for every .mgl under tests/fixtures/mgl/lint and tests/fixtures/mgl/register_planner that parses, canonical text before == after lint, two calls give equal reports (findings, rulesRun, rulesSkipped), forward and reverse order give equal reports per plan; prints "mgl_lint_purity_check: OK plans=N"
- [ ] T011 [US2] Register `core.mgl_lint_purity` (mg_core only) in tests/mgl/CMakeLists.txt

## Phase 5: User Story 3 - Lint report in the repair turn (P3, cited)

- [ ] T012 [US3] Run `core.prompt_kit_plan` (MG-625 evidence for AC-2) and record the result in the hand-back; no code change

## Phase 6: Polish

- [ ] T013 Run interface index check (mode check, 0 defects) and test honesty; regenerate interface-index.json if the MCP schema change requires it
- [ ] T014 Run the targeted tests: `^(core\.register_planner|cli\.mgl_registers.*|core\.mgl_lint_purity|core\.mgl_lint|unit\.mcp_mgl_registers_bounds|core\.prompt_kit_plan|governance\.(interface_index|r6_test_honesty))$`

## Dependencies

T002 -> T003 -> T004 -> T005 -> (T006, T007, T008) -> T009; T010 -> T011 independent of US1; T012 independent; T013-T014 last.

## Parallel opportunities

T006/T007/T008 touch different files; US2 (T010-T011) can proceed beside US1.

## Implementation strategy

MVP = US1 (T002-T009). Then US2, then the cited US3 run and polish.
