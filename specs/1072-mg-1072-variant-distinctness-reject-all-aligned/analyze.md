# Specification Analysis Report: MG-1072

Produced by `/speckit-analyze` (Skill tool) on 2026-12-10 over spec.md, plan.md, tasks.md, data-model.md,
contracts/distinctness-and-reject-all.md, contracts/aligned-audition.md and the constitution, before any
implementation of MG-1072.

| ID | Category | Severity | Location(s) | Summary | Recommendation / disposition |
|----|----------|----------|-------------|---------|------------------------------|
| I1 | Inconsistency | MEDIUM | tasks T012 `preview_crash`; tasks Dependencies | The US2 case builds "an aligned plan", which is US3 code, while the dependency section says US2 does not need US3. | Remediated in tasks.md: `preview_crash` uses the existing MG-500 `prepareAbPair` / `planAbSwitch` only; the aligned-plan variant of the crash case is added to T016. |
| C1 | Coverage | LOW | spec SC-006 (under 60 s); tasks T002 (TIMEOUT 300) | The 60 s target is only bounded by a 300 s CTest timeout. | Remediated in tasks.md: T011, T015 and T019 record each check's elapsed time from the CTest log in the evidence log and compare with 60 s. |
| U1 | Underspecification | LOW | spec FR-013 "every channel used by any loaded variant"; contract `planAlignedStop` "every variant" | "Loaded" variants equal the plan's variants (the plan is built only from loaded variants). | Consistent; recorded here, no change. |
| U2 | Underspecification | LOW | spec FR-005; plan design 3 | Old results' keys derived on load need the candidate version; a removed (cleaned-up) candidate cannot be read. | Covered by FR-005 "unknown, never distinct" and `unknownKeys()`; T010 handles a load failure as unknown. |
| D1 | Dependency | LOW | tasks T001, T006 | T006 depends on MG-1068's builtin catalog having a recipe with two or more roles. | Assumption stated in the spec (fallback rule); T006 fails loudly if no such recipe exists. |

No constitution conflicts: offline Qt-free core with no provider (II, FR-015), no new engine (III), independent
pairwise cross-check of groups and a transport stub for releases (IV), tests before code (V), no rating or listening
claim (VI), rejection records carry ids, hashes, rationale and actor only (VII), audition and reject-all never write a
version (Studio 2.0 single mutable score).

## Coverage summary

| Requirement | Has task | Task IDs |
|---|---|---|
| FR-001 canonical key | yes | T003, T005, T008 |
| FR-002 scoped key | yes | T005, T008 |
| FR-003 duplicate mark | yes | T004, T007, T009 |
| FR-004 groups on view | yes | T007, T010 |
| FR-005 old records | yes | T007, T010 |
| FR-006 recipe diversity + event report | yes | T006 |
| FR-007 reject-all | yes | T012, T014 |
| FR-008 no mutation | yes | T012 |
| FR-009 all or none, crash | yes | T012, T013 |
| FR-010 refusals | yes | T012 |
| FR-011 aligned plan | yes | T016, T017, T018 |
| FR-012 switch releases | yes | T016, T018 |
| FR-013 stop/cancel | yes | T016, T018 |
| FR-014 no partial note | yes | T016, T018 |
| FR-015 Qt-free, offline | yes | T020 |
| FR-016 test names | yes | T002, T005, T012, T016 |
| SC-001..SC-006 | yes | T005, T006, T012, T016, T011/T015/T019 |

Unmapped tasks: none (T001 setup, T021/T022 evidence).

## Metrics

- Requirements: 16 FR, 6 SC
- Tasks: 22
- Coverage: 100% of FR and SC
- Ambiguities: 0 open; duplications: 0; critical issues: 0

## Next actions

No CRITICAL or HIGH findings. I1 and C1 are remediated in tasks.md in the same commit as this report (lead-agent
default for an autonomous run). Implementation waits for the lead's word that MG-1068 has converged (tasks T001).
- MG-1073 plan (2026-12-10, before implement): contract gained `VariantJobService::difference` and tasks T010a, so the MG-1073 difference column reads stored data through the core.
