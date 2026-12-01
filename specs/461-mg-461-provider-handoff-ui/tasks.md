# Tasks: MG-461 Provider handoff UI

**Input**: specs/461-mg-461-provider-handoff-ui/ (plan, spec, research, data-model, contracts/provider-handoff.md,
quickstart). Tests are required (constitution V).

## Phase 1: Setup

- [X] T001 Register `core.provider_handoff` (executable `provider_handoff_check`, mg_core only, "provider_handoff_check: OK") in tests/composer_controls.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write `include/midigenesis/orchestration/provider_handoff.h` per contracts/provider-handoff.md
- [X] T003 [P] Write `tests/core_standalone/provider_handoff_check.cpp` (preview and apply; budget, unknown requests, offline-only roles, invalid target)
- [X] T004 [P] Write `tests/gui/test_provider_handoff_dialog.cpp` (offscreen, SQLite, consent declined/accepted, reopen, offline, read-only, names)
- [X] T005 Build Release and record the red phase in .autonomy/evidence/MG-461/red-phase.log

## Phase 3: User Story 1 - Move unfinished work (P1)

- [X] T006 [US1] Implement `previewHandoff` classification (keep_done, keep_in_progress, keep_unresolved via MG-494 resumeOverview, keep_same_profile, keep_offline_role via RoleProfile::mayUseProvider, switch) in src/orchestration/provider_handoff.cpp
- [X] T007 [US1] Implement `applyHandoff` (person only, read-only refusal, preview recheck, MG-494 switchProvider per switched task)

## Phase 4: User Story 2 - Context preview (P1)

- [X] T008 [US2] Context summary per switched task and full MG-361 context of the first one (`buildTaskContextFor`)

## Phase 5: User Story 3 - Consent and budget rechecked (P1)

- [X] T009 [US3] Budget recheck (MG-485 session budget exists; remaining requests >= switching; known cost limit; unknown-cost attempts named); consent required for provider targets at apply
- [X] T010 [US3] Implement src/gui/provider_handoff_dialog.{h,cpp} (role and target combos, task table, context preview, consent note, budget line, Hand off with host consent check, read-only)

## Phase 6: Polish

- [X] T011 [P] Research note docs/round3/research/mg-461-provider-handoff-ui.md; register S823; capability rows; research/ux checks
- [X] T012 Release build, targeted ctest plus governance/docs/ux, core Release build and test; logs in .autonomy/evidence/MG-461/
- [X] T013 Scoped commit `feat(mg-461): ...`

Optional real validation: a handoff to a real Claude or Qwen profile followed by a real request is owner-pending (not
run; MG-496 real smoke).

## Dependencies

T001-T005 first; US1 -> US2 -> US3 (same source); polish last.

## Phase 7: Convergence

- [X] T014 Add a core.provider_handoff scenario with a known-cost limit already reached: preview insufficient and apply refused per FR-006 (partial)
- [X] T015 Make the offline-only role check unconditional (the review task's role must exist and be offline-only) per FR-002 (partial)
- [X] T016 Add a core.provider_handoff check that applying on a read-only project is refused with nothing changed per Spec Edge Cases (partial)
