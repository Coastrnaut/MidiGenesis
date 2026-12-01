# Persistence Matrix Requirements Checklist: MG-356 Persistence end-to-end

**Purpose**: Reviewer-owned requirements-quality review (depth: standard; audience: lead reviewer at merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads checklist state but never changes markers.

## Requirement Completeness

- [ ] CHK001 - Are all fingerprint components enumerated, including why events are excluded? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Does the stage list cover prompts, tasks, requests, candidates, approvals, undo and manual edits named in the input? [Coverage, Spec §FR-002]
- [ ] CHK003 - Is the archive round trip required after every stage, not only the last? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Are "canonical revision" and "pending queue" defined in observable terms? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is "acknowledged" defined (write returned success before the fingerprint was printed)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 - Is the no-network demonstration consistent with the offline rule (stand-in log, no provider)? [Consistency, Spec §FR-004, FR-006]

## Acceptance Criteria Quality

- [ ] CHK007 - Are SC-001..SC-003 countable per stage (8 of 8)? [Measurability, Spec §SC]
- [ ] CHK008 - Is a requirement present that the comparison is not vacuous (expected per-stage contents or a sensitivity check)? [Gap, Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are the in-flight request (dispatched, uncertain) and post-receipt cases addressed? [Edge Case, Spec §US2, Edge Cases]
- [ ] CHK010 - Is the undo step's persistence addressed as its own stage? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK011 - Is the process-kill versus power-cut limitation stated? [Honesty, Spec §Non-goals, Assumptions]

## Dependencies and Assumptions

- [ ] CHK012 - Are the exercised features (MG-339/340, MG-361, MG-379, MG-353/354) named? [Dependency, Spec §Design basis]

## Notes

- Generated autonomously; every item left unchecked for the lead's review.
