# Build Requirements Quality Checklist: mg_ledger evidence, owner-review, baseline and CI evidence

**Purpose**: Unit tests for the requirements of MG-839 (R6-263) at the merge gate (build domain set)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met, not that code is done.

## Completeness

- [ ] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including negative cases (stale page, planted history changes, refused CI runs, malformed input)? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Are all four ported command families (evidence, owner-review, baseline, ci-evidence) covered by a functional requirement each? [Completeness, Spec §FR-001..FR-006]
- [ ] CHK003 - Are the planted variants of the differential comparison enumerated rather than left open? [Completeness, Spec §US1-AS2]
- [ ] CHK004 - Are the planted baseline negative cases of the replaced harness enumerated? [Completeness, Spec §US2-AS2]
- [ ] CHK005 - Is the behaviour without an input file for ci-evidence specified? [Completeness, Spec §FR-007]

## Clarity

- [ ] CHK006 - Is "byte-identical" defined measurably (equal SHA-256 of the written files)? [Clarity, Spec §US1-AS1, SC-001]
- [ ] CHK007 - Is "keep their names and verdicts" defined (same CTest names; same exit code and defect line per case)? [Clarity, Spec §FR-008, SC-002]
- [ ] CHK008 - Are success criteria quantified (counts of variants and negative cases, 100% agreement)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK009 - Is "the Python output" pinned to named generators and their write mode (UTF-8, LF)? [Clarity, Spec §FR-001, FR-002]

## Consistency

- [ ] CHK010 - Do the clarifications (offline, gh export as input) agree with FR-007 and FR-010? [Consistency, Spec §Clarifications]
- [ ] CHK011 - Do spec Assumptions on which Python files stay agree with plan Assumption A1 and FR-009? [Consistency, Plan §Assumptions]
- [ ] CHK012 - Is the one intended difference (`recorded_by`) stated consistently in spec FR-006 and plan A3? [Consistency]
- [ ] CHK013 - Is "names unchanged" consistent with adding `governance.r6_ledger_cpp_evidence_diff` (one stated addition)? [Consistency, Spec §FR-008, Plan §A7]

## Error and exit-code semantics

- [ ] CHK014 - Are exit codes specified for every command outcome (0 ok, 1 problem/stale/refused, 2 usage or unreadable input)? [Completeness, Contracts §cli.md]
- [ ] CHK015 - Is the behaviour where the Python tool raises (exit 1, empty stdout, stderr reason) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is it stated that no new exit codes are introduced beyond those of the Python tools? [Consistency, Contracts §cli.md]

## Traceability

- [ ] CHK017 - Does every acceptance scenario map to a named test (governance.owner_review, baseline_integrity, baseline_report, ci_evidence, r6_ledger_cpp_evidence_diff, baseline_negative)? [Traceability, Spec §Independent Test]
- [ ] CHK018 - Are the evidence files named (ledger-diff.md, parity.md under .autonomy/evidence/MG-839/)? [Traceability, Spec §FR-009, FR-011]

## Constraints

- [ ] CHK019 - Are the Qt-free, offline and no-download constraints stated? [Constraints, Spec §FR-010]
- [ ] CHK020 - Is the portable rule (standard C++20, CMake, CTest; no windows.h/COM/.NET/Win32/cmd/powershell) stated? [Constraints, Spec §FR-010]
- [ ] CHK021 - Is it stated that evidence holds no credentials or ledger content? [Privacy, Spec §FR-011]
- [ ] CHK022 - Is it stated that tests never write the live ledger or the real generated pages? [Constraints, Spec §FR-010]
- [ ] CHK023 - Is the parity-before-deletion rule with recorded verdicts and same-commit deletion stated? [Constraints, Spec §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
