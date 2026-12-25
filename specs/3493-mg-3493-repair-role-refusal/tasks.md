# Tasks: MG-3493 Repair refused for a role without permission

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/repair-permission.md, quickstart.md
**Tests**: required (AC-1, AC-2). Qt-free, in-memory songs, no provider.

Feature regex: `^backlog\.mg3493\.ac0[12]$`
Regression regex: `^core\.findings_repair$|finding_audition`
Planted: `planted-open-check` (ac01), `planted-closed-check` (ac02).

## Phase 1: Setup

- [X] T001 In include/midigenesis/shell/findings_repair.h add `struct RepairRequester { std::string role; }` ("empty = the person; otherwise a role id"), `inline constexpr const char* kRepairNotPermitted = "repair.not_permitted";`, the overload `RepairResult requestRepair(const Composition&, const analysis::Finding&, const RepairRequester&)`, and put `repair.not_permitted` first in the header's refusal-order comment and in the RepairResult `code` comment

## Phase 2: User Story 1 - A role that may not change music cannot repair it (P1)

- [X] T002 [US1] In src/shell/findings_repair.cpp implement the overload: when `role` is non-empty and `orch::findRoleProfile(role)` is null or has `proposesChanges == false`, return status "refused", code `repair.not_permitted`, message naming the role, `originalHash = songHash(song)`, and leave repairedHash, diff, scopeChange, violatedLocks and repaired empty, before any other check (FR-002, FR-003); otherwise call the existing path; the two-argument function calls the overload with an empty role (FR-005)

## Phase 3: User Story 2 - A permitted role is not refused for that reason (P1)

- [X] T003 [US2] No product code beyond T002: permitted requesters reach the unchanged MG-1057 path (FR-004)

## Phase 4: Tests

- [X] T004 [P] Write tests/core_standalone/repair_permission_check.cpp mode `ac01`: an in-memory song with a hanging note (MG-1055 finding with a set_end preview, as tests/core_standalone/findings_repair_check.cpp), one locked-note finding and one finding without preview; the expected table refuses independent_critic, harmonic_analyst, rhythmic_analyst, mix_texture_reviewer, reviewer, coordinator and "no_such_role"; for each, every request gives `repair.not_permitted`, the code differs from repair.locked and repair.outside_scope, and `songHash` before and after is equal; planted `planted-open-check` (a stand-in giving the person's result for every role) must be reported unequal; prints `repair_permission_check: OK`
- [X] T005 Mode `ac02` of the same file: for each of the 14 permitted roles (lead_composer, music_theorist, melody_specialist, harmony_specialist, rhythm_specialist, bass_specialist, percussion_specialist, counterpoint_specialist, orchestrator, expression_specialist, transition_specialist, form_specialist, genre_specialist, revision_specialist) the result equals the two-argument (person) result in status, code and repairedHash, including repair.locked for the locked case; planted `planted-closed-check` (a stand-in refusing every role) must be reported unequal
- [X] T006 Register in tests/findings_repair.cmake: `mg_test_program(mg_core_tests repair_permission_check core_standalone/repair_permission_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.mg3493.ac01 COMMAND mg_core_tests repair_permission_check ac01)` and `backlog.mg3493.ac02 ... ac02`, PASS_REGULAR_EXPRESSION "repair_permission_check: OK", TIMEOUT 300

## Phase 5: Polish

- [ ] T007 Run the feature and regression regexes through the test pool (quickstart.md); `core.findings_repair` must pass unchanged

Note: the expected tables of T004/T005 are written out in the test on purpose (an oracle independent of the role
contracts); a later change to a role's `proposesChanges` must update them in the same change.

## Dependencies

T001 -> T002 -> T004 -> T005 -> T006 -> T007; T003 is a no-op check.

## Parallel

T004 can be drafted beside T002 (different files).

## Strategy

One small core change and one test program; about 1.5 h; no split.
