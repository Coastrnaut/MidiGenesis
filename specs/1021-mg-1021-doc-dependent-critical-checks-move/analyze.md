# Specification Analysis Report: MG-1021

Artifacts: spec.md, plan.md, tasks.md (T001-T011), research.md, data-model.md, contracts/assertion-map.md, constitution.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec.md SC-003; tasks.md T011 | SC-003 compares with the counts "before the change", but no task records the before counts. | During implement, run the unchanged check once (or take the last log) and record the item/coverage counts in the T011 notes before comparing. |
| I1 | Inconsistency | LOW | plan.md Project Structure ("if the batch parity check needs") vs tasks.md T008 | The plan leaves the parity record edit conditional; the tasks make it definite (batch-parity flags a registered test without a record). | Accept tasks.md wording; the record's historical cases stay unchanged. |
| I2 | Inconsistency | LOW | spec.md FR-004 ("all existing planted cases keep their verdicts") vs T007 | `stale_markdown` keeps its verdict only when run with `--docs-view`. | Already handled by T007 (the planted case passes the option); no spec change. |
| C1 | Coverage | LOW | spec.md FR-005 | Assertion map exists as contracts/assertion-map.md; T010 only copies a summary into comments. | None. |

**Coverage Summary**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 typed ledger source + field reason | Yes | T002, T003, T004 | |
| FR-002 no prose input in the critical check | Yes | T005, T006 | |
| FR-003 docs-view option and docs test | Yes | T007, T008 | |
| FR-004 planted cases | Yes | T004, T005, T007 | |
| FR-005 assertion map | Yes | contracts/assertion-map.md, T010 | |
| FR-006 dispositions rows | Yes | T009 | |
| SC-001 | Yes | T004, T011 | |
| SC-002 | Yes | T005, T011 | |
| SC-003 | Yes | T011 | see U1 |
| SC-004 | Yes | contracts/assertion-map.md | 12 rules |

**Constitution Alignment Issues**: none. The ledger is only read (records are not rewritten), the tooling stays C++
(mg_repo_check) with planted negatives, and nothing reads out/ or the holdout.

**Unmapped Tasks**: T001 (setup research check), which supports FR-001.

**Metrics**: 6 FR + 4 SC = 10 requirements; 11 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

## Next Actions

No CRITICAL or HIGH findings: proceed to `/speckit-implement`, recording the before counts for SC-003 (U1).
Remediation of U1 is folded into T011's notes; no artifact edit is needed before implementation.
