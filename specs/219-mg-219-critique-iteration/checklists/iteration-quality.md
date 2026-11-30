# Critique Iteration Requirements Quality Checklist: MG-219

**Purpose**: Reviewer-owned unit tests for the MG-219 requirements (bounded loops, stopping rules, traceable before/after, rollback, provider budget, honest reporting)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all stop reasons enumerated, with the condition for each? [Completeness, Spec §FR-003]
- [x] CHK002 - Are all fields of a round record (measurements, patch, revisions, counts, decision) listed? [Completeness, Spec §FR-004]
- [x] CHK003 - Are the error codes for bad options, bad rollback rounds and non-reproducible proposals specified? [Completeness, Spec §Edge Cases, Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "finding load" defined exactly, including what stays fixed between rounds? [Clarity, Clarifications]
- [x] CHK005 - Is the acceptance rule (margin, non-growing finding count) unambiguous? [Clarity, Clarifications]
- [x] CHK006 - Is "stagnation" quantified (patience as consecutive rejected rounds)? [Clarity, Clarifications]
- [x] CHK007 - Is the patch choice per round and the seed schedule defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the private-copy requirement consistent with rollback proposals reaching the score only by approval? [Consistency, Spec §FR-001, §FR-005]
- [x] CHK009 - Are the provider budget rules consistent between US3 and the Clarifications (stop rather than continue offline)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-002 be verified by an independent re-measurement of the load? [Measurability, Spec §SC-002]
- [x] CHK011 - Can SC-003 (rollback reproduces the recorded revision) be verified through the shared state? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK012 - Are no-finding, no-candidate, cancellation and time-budget scenarios covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is locked material addressed for every round? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Is the honest basis statement (measured symbolic deltas, no audio, no quality claim) required in the report? [Non-functional, Spec §FR-007]
- [x] CHK015 - Are all budgets bounded with explicit ranges so no unbounded call path exists? [Non-functional, Spec §FR-006, Clarifications]

## Dependencies & Assumptions

- [x] CHK016 - Are the dependencies on MG-216 measurements and MG-217 patches documented? [Dependency, Assumptions]
- [x] CHK017 - Are sources S036 and S063 tied to concrete decisions? [Traceability, Research]

## Notes

- `/speckit-implement` reads this checklist but never toggles its markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; acceptance margin, stop conditions and no-quality-claim wording cross-checked.
