# Tasks: Whole-mix register planner (MG-638)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/register-planner.md, quickstart.md
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

Requirement map: FR-001/002/003 lanes and bands; FR-004 overlaps; FR-005 measure-then-choose; FR-006 determinism;
FR-007 no mutation; FR-008 CLI; FR-009 MCP; FR-010/011/012 studio; FR-013 errors; NFR-001..004; SC-001..005.

## Phase 1: Setup

- [X] T001 Add `tests/round5_register_planner.cmake` (core check program `register_planner_check` in mg_core_tests, CTest `core.register_planner` with PASS_REGULAR_EXPRESSION "register_planner_check: OK", TIMEOUT 600; CLI smoke tests `cli.mgl_registers` and `cli.mgl_registers_same_path`) and one `include(...)` line in tests/CMakeLists.txt
- [X] T002 [P] Write fixture plans in tests/fixtures/mgl/register_planner/: `crowded.mgl` (no REGISTERs; bass, keys comp, sustained pad, engine lead, arpeggio co-sounding), `layered.mgl` (already whole-mix layout), `theme_only.mgl` (THEME tracks + drums), `broken.mgl` (parse error)

## Phase 2: Foundational (score core, blocks all stories)

- [X] T003 Write red-phase core checks in tests/core_standalone/register_planner_check.cpp for the score core: collision count equals `analysis` metric `arrangement.register_collisions` on compiled fixtures (FR-004, R1); octave proposal lowers collisions on a hand-built colliding score and `applyScoreRegisterPlan` reproduces `after` exactly (SC-004); locked track and track with a locked note get shift 0 and fixedReason (FR-010); every shifted note inside the gate range; bass stays lowest; determinism (FR-006); drums ignored; empty/no-pitched score gives rate 0 and no change
- [X] T004 Create include/midigenesis/arrange/register_planner.h with RegisterBand, RegisterLane, registerLanes() (low 28..45, mid 43..67, melody 60..84, high 79..93), laneForRole, isPitchedTrack, CollisionStats/PairCollision, ScoreTrackPlan, OverlapFlag (max 64), ScoreRegisterPlan, ScorePlanOptions, planScoreRegisters, applyScoreRegisterPlan, scoreRegisterPlanJson, bandText
- [X] T005 Implement src/arrange/register_planner.cpp: collision masks over relative shifts -48..+48 step 12; coordinate descent over {0,-12,+12,-24,+24}, at most 4 passes, strict improvement; gate range via theory::instrumentForTrack; bass-lowest constraint; lock handling; overlap flags sorted by colliding notes
- [X] T006 Record red phase: build the check before T004/T005 bodies exist (or with stubs) and save the failing output to .autonomy/evidence/MG-638/red-phase.log

## Phase 3: User Story 1 - MGL plan layout (P1) MVP

Independent test: `crowded.mgl` gets a suggestion with lower mean collisions over seeds 1-3; input unchanged.

- [X] T007 [US1] Extend tests/core_standalone/register_planner_check.cpp with plan checks: crowded fixture changed=true and afterMean < beforeMean; every suggested band inside the gate range and at least the engine minimum (FR-002); proposedText parses and re-planning it keeps or lowers collisions; input Document equals a copy taken before (FR-007); layered fixture never gets a worse suggestion (FR-005); theme tracks fixed with reason "theme track"; broken fixture errorCode registers.parse / invalid plan registers.invalid / bad seeds registers.seeds; no-pitched plan ok and unchanged; candidate that fails to compile is listed and not chosen; same report twice (FR-006); sustained pad displaced from a sustained keys lane (FR-003)
- [X] T008 [US1] Create include/midigenesis/mgl/register_plan.h (RegisterPlanOptions seeds default {1,2,3} with 1..3 entries, PlanTrackBand, PlanCandidate, RegisterPlan, planRegisters, planRegistersFromSource, registerPlanJson, formatRegisterPlan)
- [X] T009 [US1] Implement src/mgl/register_plan.cpp: semantic validation, arrangement co-sounding sections, compile per seed, lanes / lanes_missing / octaves candidates, clamp into gate range, widen with mgl::probeEngine, measure with arrange::registerCollisions, choose strictly lower mean, overlaps before/after with section names and mute hints, proposed Document + canonical text via mgl::formatText; sanitize and bound message/hint text and cap overlaps at 64 (NFR-004)
- [X] T010 [US1] Add `mgl registers PLAN [--seeds a,b,c] [--json] [--out FILE]` in src/cli/mgl_cli.cpp (usage text, exit codes 0/2/3/4/5/6, `registers.same_path` refusal via std::filesystem::weakly_canonical comparison, atomic write)
- [X] T011 [US1] CLI smoke tests in tests/round5_register_planner.cmake: text output contains "collisions before=" on crowded fixture; `--out` to the input path exits 5

## Phase 4: User Story 2 - MCP tool (P1)

Independent test: `mgl.registers` result validates against its output schema; tool is ReadOnly.

- [X] T012 [US2] Add MCP cases to tests/unit/test_mcp_registry.cpp: tool listed, ReadOnly, capability mgl.read; crowded plan result ok, changed, proposedText present, schema-valid; malformed source ok=false parseOk=false; seeds array of 4 rejected by schema
- [X] T013 [US2] Register `mgl.registers` in src/mcp/mgl_tools.cpp (input `source` 1..262144 chars, optional `seeds` 1..3 integers 0..2147483647; output schema; handler calls mgl::planRegisters)
- [X] T014 [US2] Regenerate tool catalogue and MCP interop fixtures with `python -I tests/scripts/mcp_refresh_goldens.py <abs midigenesis_mcp.exe> 0.1.0`; run mcp tests

## Phase 5: User Story 3 - Studio review dialog (P2)

Independent test: offscreen, open/cancel changes nothing; apply = one undo step; locked track unchanged; stale refused.

- [X] T015 [US3] Write tests/gui/test_register_planner_dialog.cpp (offscreen): dialog lists tracks; opening changes nothing; Apply commits one undo step whose collisions equal the shown after; locked track notes unchanged and row says locked; no-improvement song disables Apply; stale token refused with message and song unchanged; all named controls focusable with accessible names
- [X] T016 [US3] Implement src/gui/register_planner_dialog.{h,cpp} (objectNames registerPlannerDialog, registerPlannerSummary, registerPlannerTable, registerPlannerOverlaps, registerPlannerApply, registerPlannerClose)
- [X] T017 [US3] Add Tools > "Register planner..." (`actionRegisterPlanner`) in src/gui/mainwindow.cpp opening the dialog on the current document
- [X] T018 [US3] Add the actionRegisterPlanner / registerPlannerDialog rows to docs/round3/ux/capability-map.md (Analyze workspace, Both, steps 2) and run `python -I scripts/ux_capability_check.py`

## Phase 6: Polish and verification

- [X] T019 Write scripts/register_layout_measure.py (reads docs/lab/songs*/ *.mgl read-only, writes only under --out; "as written" and "no layout" variants; seeds 1-3; per-song table; at most 4 helper processes) and run it; save .autonomy/evidence/MG-638/lab-measurement.md and raw JSON
- [X] T020 [P] Document the CLI subcommand where mgl subcommands are listed (docs reference/help text if present) and add the feature note to docs/round5 only if an existing index requires it
- [X] T021 Build Release and Qt-free core release (-j 16); run targeted tests (core.register_planner, cli.mgl_registers*, mcp, gui register planner) and regressions (mgl, lint, mcp, gui, ux, metric, plus the existing threat/surface governance checks for SC-005) with logs in .autonomy/evidence/MG-638/
- [X] T022 Scoped commits in the slot (no push, no ledger)

## Optional real validation (not required, not run)

- Blind listening of before/after lab songs (research lead's protocol); no provider runs are needed by this feature.

## Dependencies

Setup → Foundational (T003-T006) → US1 (T007-T011) → US2 (T012-T014, needs US1 core) and US3 (T015-T018, needs
Foundational only) in parallel → Polish. Parallel: T002 with T001; US2 and US3 on disjoint files.

## Implementation strategy

MVP = Foundational + US1 (CLI). Then MCP, studio, measurement.

## Phase 7: Convergence

- [X] T023 Check in tests/core_standalone/register_planner_check.cpp that a candidate layout failing to compile is listed with its failure and never chosen per FR-005 (partial)
- [X] T024 Check that a drums-only plan is reported ok, unchanged, with the "no pitched parts" note per FR-013 (partial)
- [X] T025 Check that a plan whose current layout fails to compile reports `registers.compile` with no proposal per FR-013 (partial)
