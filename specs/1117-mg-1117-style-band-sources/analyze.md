# Specification Analysis Report: MG-1117

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| D1 | Duplication (cross-feature) | MEDIUM | FR-001, T002; MG-1116 FR-002 | MG-1116 also needs the `evidence/literature/C##.json` bytes (all claims) after the merge, read from git objects at a pinned commit; this feature copies C13/C15/C16 into tests/fixtures. Two pinned stores of the same bytes can drift. | At implement, if MG-1116 has landed a shared fixture or pin list for the literature JSON, read C13/C15/C16 from it instead of a second copy; otherwise keep this copy and note it for MG-1116. |
| U1 | Underspecification | LOW | T003 | "temporary root copy" for the pinned-root test: which files the copy contains is not listed. | The copy holds the band file, registry, `metric_style.cpp` and the fixture directory, and omits `docs/lab/paper/evidence/literature/`. |
| A1 | Ambiguity | LOW | SC-003 | "7 of 7 self-test mutations" relies on the current self-test list. | If the self-test list changes before implement, the count follows it (wording note). |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T002, T004 |
| FR-002 | Yes | T001, T005 |
| FR-003 | Yes | T003, T006 |
| FR-004 | Yes | T003, T004 |
| FR-005 | Yes | T007 |
| FR-006 | Yes | T004 (no band, registry or C++ edits) |
| FR-007 | Yes | T004 |
| FR-008 | Yes | T003 |

**Constitution alignment**: no conflicts.

**Unmapped tasks**: none.

**Metrics**: 8 FR, 3 SC, 8 tasks, coverage 100%, ambiguity 1, duplication 1 (cross-feature), critical 0.

**Next actions**: no critical issues; D1 is resolved at implement time against MG-1116's landed form.

**Amendment 2026-12-10 (found while specifying MG-1119)**: the repository checks out with `core.autocrlf`, so a sha256-checked text fixture needs a `-text` line in the attributes file at the repository root; a new FR was added to the spec and the setup task now adds that line. Coverage stays 100%.
