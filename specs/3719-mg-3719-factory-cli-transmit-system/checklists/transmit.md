# Transmit Guard and Record Honesty Checklist: MG-3719

**Purpose**: Unit tests for the requirements of the factory CLI transmit check, record honesty, the dry-run print and plan-hash stability
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the exact composition of the transmitted bytes (separator, order, trimming) specified for both the with- and without-system cases? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Is it stated which component's rule is authoritative so the invoker, factory route and studio preview cannot drift? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the refusal code, timing ("before the program starts") and effect on the cell defined for a byte difference? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are `reached_model`, `model_served` and token counts defined for every pre-start refusal kind (preflight, transmit mismatch, start failure)? [Completeness, Spec §FR-004..FR-006, Edge Cases]
- [ ] CHK005 - Is the dry-run system block's position, markers and exactness specified? [Completeness, Spec §FR-007, contracts/transmit.md]

## Requirement Clarity

- [ ] CHK006 - Is "no model_served" defined as a concrete value rather than left open (absent vs empty)? [Clarity, Spec §Assumptions]
- [ ] CHK007 - Is "the program actually started" defined in observable terms independent of the stream content? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "the model the stream reported" distinguished from the pinned model? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 - Do FR-002 (keep the system text on the transmitted side) and FR-001 (shared rule) agree with the studio's preview check described in the contract? [Consistency, Spec §FR-001/FR-002, contracts/transmit.md]
- [ ] CHK010 - Do the AC-2 test level in Clarifications, User Story 2 and Assumptions describe the same negative case? [Consistency, Spec §Clarifications]
- [ ] CHK011 - Is the CLI-only scope of the reached_model rule consistent across FR-004, Edge Cases and the data model? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK012 - Are AC-1..AC-4 each traceable to at least one acceptance scenario and FR? [Traceability, Spec §User Stories]
- [ ] CHK013 - Are SC-001..SC-005 measurable with counts or identities rather than adjectives? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are trailing-newline and empty-system-text edge cases addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the case of a started program whose stream names no model covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the behaviour of non-CLI routes (API, mock) explicitly bounded? [Coverage, Spec §Edge Cases]

## Non-Functional, Privacy and Dependencies

- [ ] CHK017 - Is plan-hash stability (request, system and plan sha256 unchanged) stated as a requirement with a check? [Non-Functional, Spec §FR-008, SC-004]
- [ ] CHK018 - Are the no-resend, no-silent-switch and no-real-provider constraints stated or inherited explicitly? [Privacy, Gap]
- [ ] CHK019 - Is the predecessor dependency (MG-3654 sheet system text) and the diagnosis source documented? [Dependency, Spec header, research.md]
- [ ] CHK020 - Is it stated that no prompt text is newly logged by the change? [Privacy, plan.md Constitution Check]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.
