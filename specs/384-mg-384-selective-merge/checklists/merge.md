# Selective Merge Requirements Checklist: MG-384 Selective merge

**Purpose**: Unit tests for the requirements of the selective merge (reviewer-owned; requirement quality, not implementation)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied. Generated items stay unchecked.
Defaults (autonomous run): depth standard, audience reviewer (lead), focus conflict and lock rules.

## Requirement Completeness

- [x] CHK001 Is the three-way rule stated for every outcome (incoming-only, current-only, identical, both changed, delete/modify, add/add)? [Completeness, Spec §FR-003, Contract]
- [x] CHK002 Are all lockable subjects (note, track, chord, section, region) covered by the lock rule? [Completeness, Spec §FR-005]
- [x] CHK003 Are the error codes for every refusal (scope, unknown, no ancestor, nothing to merge, conflicts, stale, read-only, wrong branch) listed? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is what a committed merge records (kind, parents, decision, metadata) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "in scope" defined precisely for notes, chords, sections and constraints? [Clarity, Clarifications]
- [x] CHK006 Is "the same item" defined, including whether lock flags take part in equality? [Clarity, Clarifications]
- [x] CHK007 Is the handling of independently created notes with equal IDs unambiguous? [Clarity, Spec §FR-010]

## Requirement Consistency

- [x] CHK008 Are FR-004 (no automatic overwrite) and FR-006 (plan never merged) consistent with the MG-328 plan detachment rule? [Consistency]
- [x] CHK009 Do the identity rules match MG-383 exactly? [Consistency, Dependency]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 stated as exact counts or percentages with an independent oracle? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK011 Are track removal with surviving current work, missing tracks and renumbering covered? [Coverage, Contract]
- [x] CHK012 Is the stale target after staging covered? [Exception Flow, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Is it stated that staging writes nothing and involves no provider or network? [Security, Spec §FR-008]
- [x] CHK014 Is determinism of conflict and applied lists required? [Reliability, Spec §FR-009]
- [x] CHK015 Are conflict values free of paths, prompts and credentials? [Privacy, Gap]
- [x] CHK016 Is keyboard access to the merge deferred to MG-385 stated explicitly? [Accessibility, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK017 Are dependencies on MG-377 (common ancestor), MG-378 (merge parents), MG-382 (origin guard) and MG-383 recorded? [Dependency]
- [x] CHK018 Is the no-migration decision justified? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; history-neutral branch switch with origin guard, ID-matched diff, conflict-keeping three-way merge, keep-current default choices and restore-as-new cross-checked against oracles.
