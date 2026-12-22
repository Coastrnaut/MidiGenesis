# Specification Analysis Report: MG-1317 (part 1 of 2)

Artifacts: spec.md, plan.md, research.md, data-model.md, contracts/disclosures.md, quickstart.md, tasks.md (T001-T019),
checklists requirements.md 16/16 and disclosure-accuracy.md 18/18.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec Edge Cases AC-1 (failed save); tasks T007 | The "failed save announces nothing" case has no test step. | T007: a commit port that fails the settings write leaves the stored mode unchanged; `configurationChanged` then posts no alert. |
| C2 | Coverage | LOW | spec FR-004 (AI song flow, composer roles, contextual actions); tasks T013 | T013 drives the factory directly; that every studio path uses the window's factory is assumed, not shown. | T013: also send one plan request through `StudioAiConnection::route` so the studio path is in the count; accept the others as sharing the same factory (plan Summary, R3). |
| I1 | Inconsistency | LOW | quickstart.md regex; tasks.md regex | quickstart leaves out `test_provider_factory`, which T013 relies on for unchanged layer lists. | Add it to quickstart. |
| U1 | Underspecification | LOW | tasks T014 | The headline in the Cancelled and Failed states is not discussed. | T014: leave Cancelled and Failed unchanged (FR-006 names the finished headline only). |

No duplication, no placeholders, no constitution conflict: counting and texts are in mg_core; the tally observes only
requests that passed consent and budget; nothing new is sent or stored; tests are offline.

## Coverage Summary

| Requirement | Has task? | Task IDs |
|-------------|-----------|----------|
| FR-001 mode alert | yes | T005, T006, T007 |
| FR-002 no alert when unchanged | yes | T005, T007 |
| FR-003 reset alert, no write | yes | T008, T009, T010 |
| FR-004 per-destination record and list | yes | T002, T011, T012, T013 |
| FR-005 counts only, in memory | yes | T002, T004 |
| FR-006 offline roles in headline | yes | T003, T014, T015 |
| FR-007 start text | yes | T016, T017 |
| FR-008 planted skips | yes | T007, T010, T013, T015, T017 |
| FR-009 offline tests, mocks | yes | all test tasks |
| SC-001..005 | yes | T007, T010, T004/T013, T015, all backlog tests |

**Unmapped tasks**: none (T001, T018, T019 are setup and polish). **Metrics**: 9 FR + 5 SC; 19 tasks; coverage 100%;
ambiguity 0; duplication 0; critical 0.

## Next actions

C1, C2, I1 and U1 fixed in the same commit (tasks T007, T013, T014; quickstart). Ready for implement. AC-3 (US3) may be
split off by the lead as part 2 of 2 without changing the other stories.
