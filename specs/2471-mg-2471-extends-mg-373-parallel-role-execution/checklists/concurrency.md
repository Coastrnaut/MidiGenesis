# Concurrency Requirements Quality Checklist: Transaction scope of concurrent edits (MG-2471)

**Purpose**: Unit tests for the requirements of the transaction scope statement and the concurrent-edit proof
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all four surfaces named, in a fixed order, in the statement requirement? [Completeness, Spec §FR-001]
- [ ] CHK002 - Does the spec list every claim each surface row must carry (actor, unit, serialization, writable branches, stale outcome)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the batch rule stated with all of its parts (immutable snapshot, single writer, plan order, moved-base outcome)? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are the no-retry and no-rebase rules stated as requirements, not only as narrative? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is the all-or-nothing rule for an ordered sequence of edits stated? [Completeness, Spec §FR-007]
- [ ] CHK006 - Is the agent draft-only rule stated for both agent surfaces? [Completeness, Spec §FR-002, §FR-008]

## Requirement Clarity

- [ ] CHK007 - Are "transaction unit", "stale edit", "head" and "base version" defined before use? [Clarity, Spec §Input terms]
- [ ] CHK008 - Is the stale outcome given as an exact code and an exact "nothing stored" consequence? [Clarity, Spec §FR-005]
- [ ] CHK009 - Is the collision branch of the concurrent scenario unambiguous, given agents may not write main? [Clarity, Spec §Clarifications]
- [ ] CHK010 - Is it clear that the parallel batch never writes an existing branch head, so its collision rule is the moved-base check? [Clarity, Spec §Clarifications, §FR-005]

## Requirement Consistency

- [ ] CHK011 - Are the surfaces in Story 1 scenario 1, FR-005 and SC-001 the same three (gui, cli, mcp)? [Consistency]
- [ ] CHK012 - Do the data-model field values match the claims required by FR-002 and FR-003? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK013 - Is the repetition count of the concurrent proof quantified? [Measurability, Spec §SC-001]
- [ ] CHK014 - Are the planted faults enumerated, each with what must be caught? [Measurability, Spec §FR-010, §SC-003]
- [ ] CHK015 - Is "every claim is matched by an observed outcome" measurable as a count? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are the recovery path (prepare again against the new head) requirements defined? [Coverage, Spec §FR-006]
- [ ] CHK017 - Are same-content, restored-content, no-change and different-branch edits addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is the analysis-only batch case addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK019 - Is determinism of the statement (same bytes) required? [Non-Functional, Spec §FR-004]
- [ ] CHK020 - Are replay-unchanged, unchanged batch digests and unchanged error codes required? [Non-Functional, Spec §FR-011]
- [ ] CHK021 - Are no provider call, no spend, no shell/network/file tool and no metric stated? [Non-Functional, Spec §FR-012]
- [ ] CHK022 - Is the assumption that the in-memory store stands in for the on-disk single-writer store documented? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
