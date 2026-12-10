# Specification Analysis Report: MG-1118

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coupling | MEDIUM | Clarifications (copy root), T002; MG-1113 | The copy-root case names `docs/lab/ep-pilot`, `songs`, `songs2`; if MG-1113 relocated those fixture folders first, the root must use their new paths (and the table would already be `hashes_v3.tsv`). | At implement, take the fixture folder list from the driver's `FIXTURE_DIRS` rather than hard-coding it in the negative script. |
| U1 | Underspecification | LOW | FR-005, T007 | `<base commit>` is not named until implement. | Record the 40-hex commit in the header and in the implement commit message. |
| A1 | Ambiguity | LOW | US2 scenario 2 | "naming the expected and actual sha256": message format given only in plan. | Plan's message text is the contract; the negative test matches `briefs sha256`. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T001 |
| FR-002 | Yes | T002, T003 |
| FR-003 | Yes | T005 |
| FR-004 | Yes | T003, T004 |
| FR-005 | Yes | T007 |
| FR-006 | Yes | T002, T006 |
| FR-007 | Yes | T008 |
| FR-008 | Yes | T002-T006 |
| FR-009 | Yes | T002 |

**Constitution alignment**: no conflicts.

**Unmapped tasks**: none.

**Metrics**: 9 FR, 3 SC, 8 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

**Next actions**: no critical issues; C1 is resolved at implement by reading the folder list from the driver.

**Amendment 2026-12-10 (found while specifying MG-1119)**: the repository checks out with `core.autocrlf`, so a sha256-checked text fixture needs a `-text` line in the attributes file at the repository root; a new FR was added to the spec and the setup task now adds that line. Coverage stays 100%.
