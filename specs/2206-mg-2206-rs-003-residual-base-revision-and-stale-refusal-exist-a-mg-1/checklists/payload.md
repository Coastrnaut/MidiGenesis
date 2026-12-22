# Payload Requirements Quality Checklist: MG-2206 One-bar diff request

**Purpose**: Reviewer check of the requirements for what the one-bar diff request carries, its stale refusal and its test oracle
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is every field of the request that could carry music (system, turns, tool calls, tool results, content blocks, tool definitions, output schema, grammar) named in the requirements or the oracle? [Completeness, Spec §US1, Plan §Fixture and oracle]
- [ ] CHK002 - Is the content of the window (changed bar before and after, neighbours after only) fully specified? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK003 - Are all refusal codes listed with the condition that triggers each? [Completeness, Spec §FR-006]
- [ ] CHK004 - Is it stated what happens to the provider (no call) when the base is stale at send time? [Completeness, Spec §FR-005, US3]

## Requirement Clarity

- [ ] CHK005 - Is "changed bar" defined precisely (which note and controller fields, onset rule for long notes)? [Clarity, Spec §FR-001, Assumptions]
- [ ] CHK006 - Is "immediate neighbour" quantified (exactly one bar each side, clamped at song start and end)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is the bar numbering of the request (1-based) stated? [Clarity, Spec §FR-003, Assumptions]

## Requirement Consistency

- [ ] CHK008 - Are the privacy rules consistent with MG-488 (private tracks never shared, metadata never read, names under toggles)? [Consistency, Spec §FR-004]
- [ ] CHK009 - Is the multi-bar behaviour (refuse, never widen) consistent between Edge Cases and Clarifications? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the success criteria countable (markers present and absent per case)? [Measurability, Spec §SC-001, SC-002]
- [ ] CHK011 - Is the planted fault (full score in an auxiliary field) named as an acceptance the test must fail on? [Acceptance Criteria, Spec §US1-3, SC-003]
- [ ] CHK012 - Is determinism stated as byte-identical output for identical inputs? [Measurability, Spec §FR-007, SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are interior, first-bar and last-bar cases each covered by a scenario? [Coverage, Spec §US1, US2]
- [ ] CHK014 - Are the no-change, multi-bar, private-only, empty-base and one-bar-song cases addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the case where the head moves between build and send covered? [Coverage, Spec §US3, Clarifications]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 - Is the no-network, no-provider, Qt-free constraint stated? [Constraint, Spec §FR-008]
- [ ] CHK017 - Is it stated that existing MG-488 and MG-3589 outputs and goldens stay unchanged? [Assumption, Spec §Assumptions]
- [ ] CHK018 - Is the relation to the open duplicate MG-3109 documented? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
