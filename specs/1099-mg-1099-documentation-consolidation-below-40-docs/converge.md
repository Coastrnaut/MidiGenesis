# Outside converge: MG-1099

- Date: 2026-12-24
- Commit: fc642405e1 (read in the code copy at main f6810460c9, which differs only in the ledger, plan.md and other specs)
- Batch: batch-01
- Outcome: gaps (2)

MG-1099 is a documentation-only pilot (spec status line: count and plan, zero deletion; plan.md:44 "no code, so no
CTest"). No FR has a product caller, and no test of the gated build names MG-1099. Each row's evidence is a file in
this folder. CR = count-record.md, DL = disposition-list.tsv (3,443 rows), DM = docs-tree-map.md.

| Item | (a) caller from entry point | (b) gate test | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 counting rule | n/a (doc only); CR section 1-2 | none (plan: no CTest) | rule text in CR; no test | no |
| FR-002 honest count | n/a; CR section 1 (2,898 owner rule, 13,536 union, 545 out, 0 unknown) | none | figures; no test | no |
| FR-003 Q7 measures | n/a; CR section 3 | none | no test | no |
| FR-004 disposition list | n/a; DL, spec-folders.tsv | none | no test | no |
| FR-005 protected rows | n/a; DL rule rows (R09 pinned, frozen, registration), quickstart.md:99 | none | no test | no |
| FR-006 zero changes outside folder | n/a; process (was true at the pilot branch) | none | — | no |
| FR-007 later deletion only after X06 | n/a; CR sections 10-12, amendments | none | — | no |
| FR-008 unknown reported | n/a; CR section 1 (R99 = 0) | none | — | no |
| FR-009 projection lines | n/a; CR section 9 | none | — | no |
| FR-010 reproducible procedure | n/a; quickstart.md procedure (reads tracked list of the commit) | none | — | see SC-001 |
| FR-011 duplicate groups | n/a; CR section 4 (5 groups, one canonical each) | none | — | no |
| FR-012 recorded commit 597bcf918 | n/a; CR header | none | — | no |
| FR-013 path rule outside docs/specs | n/a; DL rule column | none | — | no |
| FR-014 research rows "proposal, research to confirm" | n/a; DL owner column | none | — | no |
| FR-015 live readers stay keep | n/a; DL | none | — | no |
| FR-016 protected-set steps | n/a; CR section 10 | none | — | no |
| FR-017 paper merge plan, AssertionOutline kept | n/a; CR section 9/12 | none | — | no |
| FR-018 count after fixing | n/a; CR section 9 | none | — | no |
| FR-019 id split | n/a; CR section 12 (MG-1112..1126 allocated in the ledger) | none | — | no |
| SC-001 re-run gives same totals | n/a | none; no re-run on record at or after the gate | — | **yes**: not re-run (an outside re-run would read the tracked list of a commit, which this copy may not do) |
| SC-002 every path once, 0 unknown | n/a; DL | none | — | no (by reading) |
| SC-003 protected rows named | n/a; DL | none | — | no (by reading) |
| SC-004 0 files outside folder | n/a; pilot branch only, history | none | — | no (process, past) |
| SC-005 projection sums | n/a; CR section 9 | none | — | no (by reading) |
| SC-006 one canonical per group | n/a; CR section 4 | none | — | no |
| SC-007 steps, amendment text, id split | n/a; CR sections 10-12 | none | — | no |

Gaps:
1. SC-001: reproducibility is claimed but not re-run by any test or recorded run after the pilot; no gate test.
2. Record: tasks T001-T019 are all unticked and were closed on 2026-12-12 as superseded by MG-1126 (tasks.md "Closed");
   the ledger acceptance says "the feature's spec names the tests for each", but plan.md says no CTest. The lead
   decides whether MG-1099 can be recorded as a document-only pass or stays superseded. No Convergence phase appended
   (the remaining work belongs to MG-1112..MG-1126 and is not product code).
