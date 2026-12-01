# Persistent Undo Requirements Quality Checklist: MG-379 Persistent undo

**Purpose**: Reviewer-owned "unit tests for the requirements" of persistent undo (restart exactness, explicit
semantics, invariants, regression, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 Are the push/pop rules for every change kind (other, undo, redo, restore, merge) stated explicitly? [Completeness, Spec §FR-003, data-model.md]
- [ ] CHK002 Is "exact score, locks and plan state" tied to a content identity that covers all of them (and constraints)? [Completeness, Spec §US1/AC1, Clarifications]
- [ ] CHK003 Is the state for histories that begin before this feature defined? [Completeness, Spec §Edge Cases]
- [ ] CHK004 Are both undo and redo availability after restart required, not only the next undo target? [Completeness, Spec §FR-004, §US1/AC3]

## Requirement Clarity

- [ ] CHK005 Is it unambiguous whose changes are undoable and who may undo? [Clarity, Clarifications]
- [ ] CHK006 Is the behaviour of a mismatching undo/redo target through other front ends defined? [Clarity, Spec §FR-005]
- [ ] CHK007 Is "never moves a head backwards" stated consistently with MG-377's head-advance rule? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 Is the supersession of MG-327's per-session lists and refresh-clears behaviour documented, with the original intent preserved? [Consistency, Spec §Assumptions]
- [ ] CHK009 Do lock rules for undo (restore kinds may change locks, person only) match the existing service rules? [Consistency, Spec §US3]
- [ ] CHK010 Is the edit-path inventory (undo/redo end in restore) still accurate under the new design? [Consistency, plan "Constraints"]

## Acceptance Criteria Quality

- [ ] CHK011 Is the oracle for the scripted sequence independent of the implementation? [Measurability, plan "Fixture and oracle"]
- [ ] CHK012 Are SC-001..SC-004 countable over named sequences and refusal cases? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are concurrent writers (another window, command line, assistant draft) covered? [Coverage, Spec §US2/AC2]
- [ ] CHK014 Are stale, read-only, locked and mismatching-target refusals each specified with the head unchanged? [Coverage, Spec §US3, §SC-004]
- [ ] CHK015 Is the empty case (nothing to undo/redo) defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is undo across a merge defined (first parent's content)? [Edge Case, Spec §US2]

## Non-Functional Requirements

- [ ] CHK017 Is the bounded cost of reading undo state required (no replay proportional to history)? [Performance, Spec §NFR-002]
- [ ] CHK018 Is durability stated as "same save as the version" (no separate undo file)? [Durability, Spec §FR-001]
- [ ] CHK019 Are privacy (ids only) and no-network constraints stated? [Privacy, Spec §NFR-001, plan Constitution VII]
- [ ] CHK020 Is the keyboard path (existing undo/redo shortcuts in the studio) stated as unchanged? [Accessibility, Gap]

## Dependencies and Assumptions

- [ ] CHK021 Is the dependency on the MG-378 commit record documented? [Dependency, Spec §Design basis]
- [ ] CHK022 Is the removal of the 200-entry cap justified? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent self-review (2026-12-01): CHK020 was a gap; the spec non-goals now state that the studio's existing undo and
  redo shortcuts and menu actions are unchanged (they call the same document functions). Items remain unchecked.
