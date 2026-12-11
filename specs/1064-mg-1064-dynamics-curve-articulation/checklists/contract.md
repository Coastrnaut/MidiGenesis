# Contract and Requirements Quality Checklist: Dynamics curve and articulation

**Purpose**: Unit tests for the requirements of MG-1064 (velocity curve, articulation overlap policy, oracle)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md), [contract](../contracts/expression.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are all refusal codes of both operations listed in the requirements and identical to the contract table? [Completeness, Spec §FR-003, §FR-006, Contract]
- [x] CHK002 - Is the interpolation of the curve (between, before and after breakpoints) fully defined? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the treatment of locked notes inside editable tracks specified for both operations? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Is what the report contains (edited, clamped, locked counts) specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 - Is the legato overlap policy stated with exact limits (different pitches, equal pitches, span end)? [Clarity, Spec §FR-005]
- [x] CHK006 - Is "next onset" defined for chord tracks? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "meaningful contour" made measurable? [Measurability, Spec §US1, SC-001]
- [x] CHK008 - Is each oracle code defined by an exact condition? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 - Is the copy-on-success rule consistent across FR-003, FR-006 and the clarifications? [Consistency]
- [x] CHK010 - Do the planted-fault scenario counts (US2.4) match the oracle code definitions? [Consistency, Spec §US2, §FR-007]

## Acceptance Criteria and Coverage

- [x] CHK011 - Do AC03 and AC04 each map to a Given/When/Then scenario, a negative scenario and a success criterion with named evidence? [Traceability]
- [x] CHK012 - Are notes that start before the span but end inside it addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is clamping behaviour at both velocity limits specified? [Edge Case, Spec §US1.4]

## Non-Functional, Dependencies and Assumptions

- [x] CHK014 - Are the offline, Qt-free and no-listening-claim constraints stated? [Assumption]
- [x] CHK015 - Is the relation to MG-1063 (same files) and to later callers (MG-1066/1067) stated? [Dependency, Spec §Input, Plan]
- [x] CHK016 - Are the default ranges (factor 0.25..2.0, overlap 0..60) given with a rationale? [Assumption, Research]

## Notes

- Review 2026-12-10 (feature agent, autonomous run): 16/16 met after one spec fix: CHK001 FR-006 now lists every
  articulation refusal code of the contract (bad_track and bad_span added).
