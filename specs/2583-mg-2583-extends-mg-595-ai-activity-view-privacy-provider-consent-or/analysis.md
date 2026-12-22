# Specification Analysis Report: MG-2583

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| E1 | Coverage | MEDIUM | spec.md FR-006; tasks.md T007, T008 | The window's "Recently cancelled" section has a code task but no assertion | In T008 also assert the section heading exists in the view's text |
| F1 | Inconsistency | LOW | spec.md FR-009 before FR-008 | Numbering order | Leave; ids are stable and referenced |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T003, T004, T005 | |
| FR-002 | yes | T003, T004 | overflow line |
| FR-003 | yes | T005 | refusal proven |
| FR-004 | yes | T009, T010 | |
| FR-005 | yes | T008 | |
| FR-006 | yes | T007 (+T008 per E1) | |
| FR-007 | yes | T005 | event count |
| FR-008 | yes | T011 | existing core.ai_activity and test_ai_activity_view |
| FR-009 | yes | T004, T009 | texts carry roles and counts only |
| SC-001..003 | yes | T005, T008, T010 | |

**Constitution Alignment Issues:** none (Qt-free core read model, nothing written or sent, mock records).

**Unmapped Tasks:** none.

**Metrics:** 9 FR + 3 SC; 12 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

**Next Actions:** proceed to implement; apply E1 inside T008.
