# Provider Alternate Checklist: Provider alternate kept in the candidate inbox (MG-2986)

**Purpose**: Requirements quality for pair storage, links, validation parity, refusals, approval independence, new-songs-only and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-writing criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is it specified that both candidates belong to the same task and attempt? [Completeness, Spec §FR-002]
- [x] CHK002 Are the exact link keys and their values named for both the main and the alternate? [Completeness, Spec §FR-002]
- [x] CHK003 Is the landing event's content with an alternate specified (which ids it names)? [Completeness, Spec §FR-004]
- [x] CHK004 Is the case "native fallback without an alternate" specified? [Gap, Data model]

## Requirement Clarity

- [x] CHK005 Is "validated exactly like the main result" spelled out as a list of checks? [Clarity, Spec §FR-003]
- [x] CHK006 Is "auditionable" defined as opening to a complete playable version? [Clarity, Spec §FR-004]
- [x] CHK007 Is the refusal code for each new refusal named? [Clarity, Spec §US2, Data model]

## Requirement Consistency

- [x] CHK008 Do the clarifications (flag on the landing, links in provenance) agree with FR-001, FR-002 and the data model? [Consistency]
- [x] CHK009 Is "no stored schema change" consistent with keeping the pair (no new column)? [Consistency, Spec §Assumptions, Research R1]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 countable (2 proposals, 0 candidates, still pending, fault caught)? [Measurability]
- [x] CHK011 Is the planted fault for the acceptance test named? [Measurability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK012 Is the all-or-nothing outcome specified when only the alternate fails a check? [Coverage, Spec §FR-003]
- [x] CHK013 Is the provenance size limit after the journal's keys are added addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Are caller-written link keys addressed? [Edge Case, Spec §FR-001]
- [x] CHK015 Is it specified that approving one leaves the other pending and unchanged? [Coverage, Spec §FR-005]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 Is new-songs-only (a landing without an alternate is stored exactly as before) stated? [Spec §FR-006]
- [x] CHK017 Are the splits (role route wiring, studio side-by-side view) named with their areas? [Dependency, Spec §Assumptions]
- [x] CHK018 Are Qt-free, offline, no provider and no metric rows stated? [Constraint, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and never changes them.
