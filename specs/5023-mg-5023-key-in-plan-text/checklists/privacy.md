# Privacy Checklist: An access key in the plan text is stored nowhere

**Purpose**: Are the requirements for keeping an access key out of the song complete, clear and measurable?
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: Every box is for an outside reader. `[x]` means that the requirement is written well enough, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Is every place named that stores a plan text or a plan, with its requirement or the feature that covers it? [Completeness, Spec §Every place]
- [ ] CHK002 Is it stated what stays stored when a new text is refused, and what happens to the other drafts? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the texts named that this feature doesn't cover? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 Is "key-like text" defined well enough to decide any given text? [Clarity, Spec §Words]
- [ ] CHK005 Is it clear what the person reads, where, and when the message goes? [Clarity, Spec §FR-002]
- [ ] CHK006 Is it stated for each refusal that it comes before anything is written? [Clarity, Spec §FR-003, §FR-006]

## Requirement Consistency

- [ ] CHK007 Do the rule, the mark and the treatment of old drafts agree with MG-4498? [Consistency, Spec §Words, §FR-007, §FR-008]
- [ ] CHK008 Do the requirements for a refused text agree with MG-4942 at a branch switch and at closing? [Consistency, Spec §User Story 1]

## Acceptance Criteria Quality

- [ ] CHK009 Can SC-001 to SC-004 each be decided by counting? [Measurability, Spec §Success Criteria]

## Edge Case Coverage

- [ ] CHK010 Is it said what happens to a key in versions, saved plans, older checkpoints and backups? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 Are a read-only song, a brief that can't be read and a plan from an AI model each addressed? [Edge Case, Spec §Edge Cases, §User Story 2]
- [ ] CHK012 Is it said what the person still has to do about a key that was stored? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK013 Is it stated which features must join together, and why? [Dependency, Spec §Assumptions]
- [ ] CHK014 Is it said which sentence waits for the owner? [Consistency, Spec §FR-008]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
