# No-Resend Checklist: MG-2570

**Purpose**: Requirements quality for the plan path's no-resend rule
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all six failure kinds (timeout, dropped connection, server error, 401, 403, rate limit) named? [Completeness, Spec §SC-001]
- [ ] CHK002 - Is the number of provider calls per failure stated as an exact count? [Measurability, Spec §FR-001, §SC-001]
- [ ] CHK003 - Is the failure report's code and wording specified? [Clarity, Spec §FR-002, Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is the announcement on fallback specified (never silent) with its text source? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK005 - Is the boundary between a failed call (no resend) and an arrived but invalid reply (repair) defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK006 - Do the rate-limit requirements agree with the budget loop's existing rule (resend only there)? [Consistency, Spec §FR-005, research R1]
- [ ] CHK007 - Does the mixed case (invalid reply, then a provider error) agree with FR-001? [Consistency, Spec §US2, Clarifications]

## Edge Cases

- [ ] CHK008 - Are the attempt-limit-1 case and mock providers addressed? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 - Is a planted pre-change loop required to fail the check? [Measurability, Spec §SC-004]

## Scope

- [ ] CHK010 - Are the MG-559 crash path and studio screens stated as unchanged and out of scope? [Scope, Spec §Assumptions]
- [ ] CHK011 - Is zero network for every test stated? [Privacy, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
