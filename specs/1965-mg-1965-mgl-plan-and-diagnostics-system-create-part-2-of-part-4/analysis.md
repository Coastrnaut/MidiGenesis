# Specification Analysis Report: MG-1965

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec.md FR-006; tasks.md | No task states a check that the stored session brief text (planBriefText) is unchanged for a draft that is marked. | In T005, also require planBriefText(draft) to hold no mark (the request-only rule). |
| U1 | Underspecification | LOW | tasks.md T006 (SC-003) | A digest with the option off against "the same request without the field set" compares the default with itself. | Treat the unchanged prompt pins and request digests of the existing tests (T009: prompt_kit, repair_turn, plan_unstated) as the SC-003 proof; keep the in-test comparison as a smoke check. |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T002 | |
| FR-002 | yes | T003, T005 | |
| FR-003 | yes | T003, T006 | |
| FR-004 | yes | T006 | |
| FR-005 | yes | T004, T008 | |
| FR-006 | partial | T003 | see C1 |
| FR-007 | yes | T007, T008 | |
| FR-008 | yes | T001, T005 | |
| FR-009 | yes | T008 | scripted mock only |
| SC-001..SC-005 | yes | T005, T006, T008, T009 | SC-003 see U1 |

**Constitution Alignment Issues:** none.

**Unmapped Tasks:** T010 (dropped-list row and evidence; cross-cutting).

**Metrics:** 9 FR + 5 SC; 10 tasks; coverage 100% (FR-006 partial); ambiguity 0; duplication 0; critical 0.

## Next Actions

No critical issues: proceed to `/speckit-implement`, applying C1 and U1 in T005, T006 and T009.
