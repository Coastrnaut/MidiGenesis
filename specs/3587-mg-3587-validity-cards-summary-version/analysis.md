# Specification Analysis Report: MG-3587

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Coverage | MEDIUM | spec.md US2 AC2; tasks.md T006 | US2 AC2 plants "a changed digest", but T006 plants only an unlisted file and a removed listed file | Add a planted case "index_files (one listed sha256 changed in index.json)" to T006 (7 of 7) |
| A2 | Underspecification | LOW | plan.md Design hold 0 | Whether the renderer accepts the index's repo-relative paths with DATA as the working directory is assumed, not shown | Confirm at implement on the planted copy (T006); it is the same call `mg_evidence cards check` makes |
| A3 | Consistency | LOW | spec.md SC-002; tasks.md T006 | SC-002 says "at least 6"; T006 states an exact count | Keep "at least"; the printed count follows T006 |

**Coverage Summary**

| Requirement Key | Has Task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 hold 0 | yes | T003, T006 | |
| FR-002 hold 1 | yes | T002, T006 | A1 |
| FR-003 hold 2 | yes | T004, T006 | |
| FR-004 hold 3 | yes | T005, T006 | |
| FR-005 read-only | yes | T001, T008 | |
| FR-006 planted | yes | T006 | |
| SC-001..SC-003 | yes | T008 | |

**Constitution alignment**: no issues (test only, mg_core untouched, Qt renderer guarded by its target, no Python).
**Unmapped tasks**: none (T001 and T007 are setup and registration).

**Metrics**: 6 FRs and 3 SCs; 8 tasks; 100% coverage; ambiguities 0; duplications 0; critical 0.

**Next actions**: no CRITICAL; apply A1 to tasks.md, then implement.
