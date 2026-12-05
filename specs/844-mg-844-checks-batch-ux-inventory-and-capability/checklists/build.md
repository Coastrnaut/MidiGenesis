# Build Requirements Quality Checklist: Checks batch: UX inventory and capability

**Purpose**: Merge-gate review of the requirements quality of MG-844 (R6-268), domain set build
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Does every behaviour of each of the four ported scripts (capability map, IA catalogue, inventory drift, GUI scan) have at least one Given/When/Then scenario? [Completeness, Spec §US1-US2]
- [x] CHK002 - Are negative scenarios specified for each defect class of the three folded harnesses? [Completeness, Spec §US2]
- [x] CHK003 - Are the generator (generate) and screenshot modes of the UX inventory covered by a requirement, not only the drift check? [Completeness, Spec §FR-001, §US1-4]
- [x] CHK004 - Is the fate of scripts outside the batch that import a deleted function specified? [Completeness, Spec §US3-4, §FR-008]
- [x] CHK005 - Are the evidence files (parity record, parity.md, ctest name diff) named in the spec or plan? [Completeness, Spec §FR-007, Plan §Design 7]

## Requirement Clarity

- [x] CHK006 - Is "unchanged verdict" defined measurably (exit code plus defect lines, defect count and digest)? [Clarity, Spec §FR-002, §Key Entities]
- [x] CHK007 - Is "byte-identical" generator output defined against a named comparison input (same live enumeration)? [Clarity, Spec §FR-003, §SC-003]
- [x] CHK008 - Are the terms "planted case", "parity record" and "live enumeration" defined? [Clarity, Spec §Key Entities]
- [x] CHK009 - Are the success criteria quantified (4/4 named tests, 100% parity cases, 0 bytes, 0 names)? [Measurability, Spec §SC-001..004]

## Requirement Consistency

- [x] CHK010 - Do the CTest names in the spec, plan and the R6-268 prompt agree (4 named tests plus the three negative tests)? [Consistency, Spec §FR-005]
- [x] CHK011 - Is the Clarification (offline, 0 USD) consistent with FR-009 and the plan constraints? [Consistency, Spec §Clarifications, §FR-009]
- [x] CHK012 - Do the plan Assumptions (ASCII inputs, header keeps old script name) agree with the spec Assumptions? [Consistency, Plan §Assumptions]

## Error and Exit-Code Semantics

- [x] CHK013 - Are exit codes 0/1/2 specified per subcommand without introducing new codes? [Clarity, Spec §FR-002, Contract cli.md]
- [x] CHK014 - Is the behaviour for unreadable inputs specified for each check (exit 2 vs DEFECT input line)? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the behaviour when the studio tool fails or times out specified? [Edge Case, Spec §Edge Cases, Plan §Design 2]

## Traceability

- [x] CHK016 - Does every acceptance scenario map to a named CTest and an evidence file? [Traceability, Spec §US1-US3]
- [x] CHK017 - Is the parity record traceable to each replaced file (replaces list) and each CTest name? [Traceability, Spec §FR-007, Data model]

## Constraints

- [x] CHK018 - Are the Qt-free, offline, no-download and no-process-start constraints stated? [Constraint, Spec §FR-004, §FR-009]
- [x] CHK019 - Is the handling of credentials (no API key variable passed to the studio tool, none in evidence) stated? [Privacy, Plan §Constitution Check VII]
- [x] CHK020 - Is the registration scope per preset (Qt-only drift and inventory negative, Qt-free checks everywhere) specified? [Constraint, Spec §Edge Cases, Plan §Design 5]
- [x] CHK021 - Is the "delete in the same commit as the registration switch" rule stated? [Constraint, Spec §FR-008, §US3-3]

## Notes

- Domain set build (preamble S4): completeness, clarity, consistency, error and exit-code semantics, traceability, constraints.
