# Race Requirements Checklist: MG-565 Concurrent edit race

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (stale approvals, re-validation, history rules)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Are both outcomes of a stale approval (re-validated disjoint, staged conflict) specified? [Completeness, Spec §FR-004]
- [ ] CHK002 - Is staleness of the musician's own edits covered, not only of approvals? [Completeness, Spec §US1 AC4]
- [ ] CHK003 - Is undo covered both before and after an approval? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "touches nothing the musician changed" defined by notes changed after the suggestion's base? [Clarity, Spec §FR-003]
- [ ] CHK005 - Are the step sequences and the disjoint/colliding variants enumerated exactly? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK006 - Is "the approval is the person's" consistent with automatic re-validation (no automatic apply)? [Consistency, Spec §FR-004, Assumptions]
- [ ] CHK007 - Are history rules consistent with durable undo (undo equals its recorded target)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 countable from test output (schedules, seeds, outcomes)? [Measurability, Spec §SC]

## Scenario Coverage

- [ ] CHK009 - Is the "no candidate yet" approval addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Are multi-process writers explicitly out of scope with a pointer to the project lock? [Assumption, Spec §Non-goals]

## Non-Functional Requirements

- [ ] CHK011 - Is the limit of randomized runs (not exhaustive over thread schedules) stated? [Assumption, research R2]
- [ ] CHK012 - Is the no-network property stated? [Gap]
- [ ] CHK013 - Is keyboard/accessibility impact stated (no new UI)? [Coverage, Spec §Assumptions]

## Dependencies and Assumptions

- [ ] CHK014 - Are MG-322, MG-324, MG-329, MG-363, MG-365, MG-366, MG-379 referenced? [Traceability, Spec header]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
