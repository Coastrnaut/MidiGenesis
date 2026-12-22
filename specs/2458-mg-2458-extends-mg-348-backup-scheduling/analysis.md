## Specification Analysis Report: MG-2458

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | LOW | tasks.md T010 | `git diff --stat main` also shows the batch-G changes this branch starts from. | Compare against the branch's own MG-2458 commits, or limit the paths to goldens, fixtures and the schema. |
| U1 | Underspecification | LOW | spec.md FR-007, tasks.md T009 | The ledger plant ("MG-348 behaviour reverted") is approximated by local test-input reverts, not a product revert. | Acceptable for a test-only feature; record the reverts and their failures in the commit. |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T003 | three ticks, all versions |
| FR-002 | yes | T004 | |
| FR-003 | yes | T005 | guarded and control |
| FR-004 | yes | T006 | |
| FR-005 | yes | T007 | |
| FR-006 | yes | T010 | |
| FR-007 | yes | T005, T009 | |
| SC-001 | yes | T003 | |
| SC-002 | yes | T005 | |
| SC-003 | yes | T006, T007 | |
| SC-004 | yes | T010 | |

**Constitution Alignment Issues:** none (mg_core untouched, offline, single workspace service, goldens unchanged).

**Unmapped Tasks:** T001, T002, T008 are setup and verification, mapped to all stories.

**Metrics:** 7 requirements and 4 success criteria; 10 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0;
high 0; medium 0; low 2.

**Next Actions:** no CRITICAL or HIGH findings; proceed to `/speckit-implement`. F1 is handled during T010 by limiting
the paths.
