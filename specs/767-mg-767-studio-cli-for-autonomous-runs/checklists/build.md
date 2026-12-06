# Build Requirements Quality Checklist: Studio CLI for autonomous runs

**Purpose**: Validate that the MG-767 requirements for the `studio auto` group are complete, clear and testable before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/auto-cli.md](../contracts/auto-cli.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are all six commands specified with params, result fields, side effect and outcomes? [Completeness, Spec §FR-001..FR-005, Contract]
- [x] CHK002 - Is each of the five arms defined by what it runs and how it selects? [Completeness, Spec §FR-003]
- [x] CHK003 - Do every story and every refusal have Given/When/Then scenarios, negative cases included? [Coverage, Spec §US1-US3]
- [x] CHK004 - Is the budget cap defined with numeric bounds per field? [Completeness, Spec §Assumptions, Data model]

## Requirement Clarity

- [x] CHK005 - Is "byte-identical on rerun" defined with what is compared and what must not vary (no wall clock)? [Clarity, Spec §FR-009]
- [x] CHK006 - Is the effect of `auto stop` on a running run and on later runs defined? [Clarity, Spec §US2, Plan §Assumptions]
- [x] CHK007 - Is "internal failure under the class of the failing step" defined with an example? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Do the outcome list and error-code table agree between spec FR-004/FR-006 and the contract? [Consistency]
- [x] CHK009 - Do the clarifications (binary, logic location, recorded plans, exit codes, offline) agree with the FRs and plan? [Consistency, Spec §Clarifications]

## Error and Exit-Code Semantics

- [x] CHK010 - Does every error code map to exactly one R6-061 class with no new exit code, and do verdicts go to result.outcome? [Spec §FR-004, §FR-006, Contract]
- [x] CHK011 - Are exits 8 and 10 stated as unreachable (no provider contacted)? [Contract]

## Traceability

- [x] CHK012 - Does each acceptance item map to one of the five named tests and an evidence file? [Traceability, Spec §SC-006]

## Constraints

- [x] CHK013 - Are Qt-free placement, dependency direction, offline (connection poll), no promotion and no credentials in results stated? [Spec §FR-007, §FR-008, §FR-010, Plan §Constitution Check]
- [x] CHK014 - Is the provider rule (offline or mock only, refused otherwise before any write) stated with its code and exit? [Spec §FR-007, §US3-1]

## Dependencies and Assumptions

- [x] CHK015 - Are the predecessor APIs (MG-758, MG-761, MG-762, MG-763, MG-764, MG-662) and what each contributes named? [Dependency, Plan §Technical Context]
- [x] CHK016 - Is the wait for MG-763 before implementation stated? [Assumption, Plan §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

- Review 2026-12-06: CHK008 needed `studio.refused.no_store` in FR-006; CHK011 needed the unreachable exits 8 and 10 stated in the spec. All 16 items met after those fixes.
