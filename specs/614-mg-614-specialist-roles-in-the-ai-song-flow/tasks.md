# Tasks: Specialist roles in the AI song flow (MG-614)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/specialist-stage.md, quickstart.md
**Tests**: Test-first (constitution V): the red-phase log is recorded before implementation.

## Phase 1: Setup

- [X] T001 Create the evidence folder `.autonomy/evidence/MG-614/` and record the source revision in `.autonomy/evidence/MG-614/README.md`

## Phase 2: Foundational (tests first)

- [X] T002 Write the Qt-free core check `tests/core_standalone/specialist_roles_check.cpp`: compile a four-track (LEAD lead with a THEME, BASS bass, DRUMS drums, PAD pad), three-section plan; tool-capable recording mock provider; coordinator with `aiSongSessionRoles()`, the MG-611 tool policy and `providerCallsPerSession = 32`, `maxSteps = 16`; assert SC-001..SC-005 (each specialist starts once, is offered a tool loop, its request names its track and carries `guard facts`; ≤ 32 calls; ≥ 1 staged proposal per specialist; score unchanged; bars within 10% of plan bars; six coordinator roles started; `stagedByRole()` lists every role) plus edges: locked BASS -> no staged bass proposal; no drum track -> rhythm note "no track"; offline (no provider) -> no provider call and specialists still stage; default session roles unchanged (FR-002); assignment windows disjoint (FR-004)
- [X] T003 Register `core.specialist_roles` in `tests/CMakeLists.txt` (mg_core_tests program, link mg_mcp for the registry resolver, PASS_REGULAR_EXPRESSION `specialist_roles_check: OK`) and add it to the core-only test list if one exists
- [X] T004 Add the header stub `include/midigenesis/orchestration/specialist_stage.h` (contract signatures only) so the check compiles; build and run to record the red phase in `.autonomy/evidence/MG-614/red-phase.log`

## Phase 3: User Story 1 - specialists write their parts (P1)

**Goal**: five specialists run per track with tools and guard facts and stage proposals. **Independent test**: `core.specialist_roles`.

- [X] T005 [US1] Implement `specialistRoles`, `isSpecialistRole`, `assignSpecialists` (melody -> first lead track else highest-median pitched non-bass/drum; bass -> first bass; rhythm -> first drum track; orchestrator -> first remaining pitched track; form -> last section of the next remaining pitched track playing in 2+ sections, else the melody track's last section; windows never share (track, section)) in `src/orchestration/specialist_stage.cpp`
- [X] T006 [US1] Implement `specialistGuardFacts` (label "guards, not quality judgements", notes, low, high, range, stepwise_share, interval_entropy, strong_beat_chord_tones (null for drums or no chords), register_overlap (null for drums), bars_covered, song_bars, plan_bars) in `src/orchestration/specialist_stage.cpp`
- [X] T007 [US1] Implement `runSpecialist`: commentary request via `detail::providerCommentary` with the assignment + facts brief; native candidate through the specialist API with an offline context; fallback `regenerate_phrase` of the window (seed + role index), authored by the role, in `src/orchestration/specialist_stage.cpp`
- [X] T008 [US1] Make the five roles runnable in the proposal stage after `music_theorist`, keep `defaultSessionRoles()` unchanged, add `aiSongSessionRoles()`, dispatch `runRole` to `runSpecialist` and log the guard facts in `src/orchestration/coordinator.cpp`
- [X] T009 [US1] Update `tests/unit/test_orch_coordination.cpp`: the not-runnable example becomes `counterpoint_specialist`; the five specialists report the proposal stage

## Phase 4: User Story 2 - fair, bounded budget (P1)

**Goal**: ≤ 32 calls, fair share, announced offline. **Independent test**: call counts in `core.specialist_roles`.

- [X] T010 [US2] Confirm `fairCallShare` counts specialists as provider roles (no code change expected) and assert in `tests/core_standalone/specialist_roles_check.cpp` that each tool loop offer is ≤ the fair share logged and that an exhausted budget logs "later roles run offline"

## Phase 5: User Story 3 - staged counts and length (P2)

**Goal**: per-role staged counts in report, log and flow status; length guard. **Independent test**: `core.specialist_roles` + `ai_song_flow` GUI test.

- [X] T011 [US3] Add `Coordinator::stagedByRole()`, `toJson()["staged_by_role"]` and the `staged per role:` log line (only when a specialist is in the order) in `include/midigenesis/orchestration/coordinator.h` and `src/orchestration/coordinator.cpp`
- [X] T012 [US3] Add `StartParams::roles`, pass `cfg.roles`, persist/read `params.roles` in the resume record in `src/gui/composer_session.h` and `src/gui/composer_session.cpp`
- [X] T013 [US3] Set `p.roles = orch::aiSongSessionRoles()` and append the per-role staged counts to the step-5 status in `src/gui/ai_song_flow.cpp`
- [X] T014 [US3] Extend `tests/gui/test_ai_song_flow.cpp`: the coordinator's role order contains the five specialists, the status names the staged counts, the provider mode stays the mock

## Phase 6: Polish and verification

- [X] T015 Build Release and run `ctest --preset windows-msvc-release -R "specialist_roles|role_tool_use|orch_coordination|ai_song_flow|task_success|journeys|role_catalog"`; save logs in `.autonomy/evidence/MG-614/`
- [X] T016 Build the Qt-free core in Release and run `ctest --preset windows-msvc-core-release -R "specialist_roles|role_tool_use|full_song|agentviz"`; save logs in `.autonomy/evidence/MG-614/`
- [X] T017 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` and fix any doc/hygiene failure caused by this change (e.g. role catalog docs)
- [X] T018 Write `.autonomy/evidence/MG-614/README.md` results (mock provider labelled, no benefit claimed, limitations) and commit scoped on `feat/mg-614-specialist-roles`

## Optional real validation (not in this feature)

- A real Claude or Qwen `aisong` run with the specialists needs a new owner-approved cap (research P1b); not performed here.

## Dependencies

T001 -> T002..T004 (red) -> T005..T008 -> T009, T010 -> T011 -> T012 -> T013 -> T014 -> T015..T018.
US1 is the MVP; US2 adds no code; US3 depends on US1.

## Parallel opportunities

T005/T006 touch one file (sequential). T009 and T012 are in different files and can run in parallel after T008.

## Requirement map

| Requirement | Tasks / tests |
|---|---|
| FR-001, FR-002 | T008, T009, T002 (default roles unchanged) |
| FR-003 | T013, T014 |
| FR-004 | T005, T002 (disjoint windows) |
| FR-005, FR-006 | T006, T007, T002 (tool loop offered, facts in request and log) |
| FR-007 | T007, T002 (score unchanged, locked BASS) |
| FR-008 | T010, T002 |
| FR-009 | T011, T013, T014 |
| FR-010 | T012 |
| FR-011 | T018 |
| FR-012 | T007 (providerCommentary minimization), T002 offline case |
| FR-013 | T013 (existing accessible status label) |

## Phase 7: Convergence

- [X] T019 Assert in `tests/core_standalone/specialist_roles_check.cpp` that a 4-call budget is respected, its exhaustion is logged ("later roles run offline") and the specialists still stage offline per US2/AC2 (partial)
- [X] T020 Assert in `tests/gui/test_composer_resume_run.cpp` that a durable run started with the AI song roles resumes with the same role list per FR-010 (partial)
