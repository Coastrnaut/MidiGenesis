# Analyze: MG-1025 (/speckit-analyze, 2026-12-09)

Inputs: spec.md (FR-001..012, SC-001..005, 4 stories, 5 clarifications), plan.md, tasks.md (T001..T024), constitution.

| ID | Category | Severity | Location | Finding | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | tasks.md T003 | "include folder of tests/harness" is wrong: `mgh::run` lives in the `mg_test_harness` static library (tests/harness/harness.cmake:12), not header-only | Fixed: T003 links `mg_test_harness`, with a fallback to a standalone test program in the same append |
| C1 | Coverage | LOW | SC-005 | No task checked that the plan lists every moved caller and kept copy | Fixed: T024 extended |
| I1 | Inconsistency | LOW | spec Clarifications vs data-model | Clarification names temp `.<target name>.<process id>-<counter>.tmp`; data-model says `<target filename>`; same meaning | Accepted (wording only) |
| A1 | Ambiguity | LOW | FR-007 / data-model CaseRule | "Insensitive" defined as simple lower-case per component; non-ASCII folding on POSIX may differ from Windows | Accepted: only ws_cli uses Insensitive today and it is a kept copy; the rule is documented in data-model |
| D1 | Dependency | LOW | tasks T001 | Implement waits on MG-1018 and MG-1006 (lead signal) | Accepted: stated in tasks start rule |

Constitution alignment: no conflicts (Qt-free platform seam, OS code only in platform_windows/posix files, no network,
no timing claims).

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T005, T009-T011 |
| FR-002 | T006, T007, T009 |
| FR-003 | T010, T011 |
| FR-004 | T005, T006, T009 |
| FR-005 | T012 |
| FR-006 | T013-T015 |
| FR-007 | T016-T018 |
| FR-008 | T019-T021 |
| FR-009 | T018, T021 |
| FR-010 | T004 |
| FR-011 | T012, T015, T023 |
| FR-012 | T024 |
| SC-001 | T006 |
| SC-002 | T007, T008 |
| SC-003 | T013, T016, T019 |
| SC-004 | T023 |
| SC-005 | T024 |

Metrics: 17 requirements, 24 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

Next: implement after the lead reports MG-1018 (and MG-1006) done.
