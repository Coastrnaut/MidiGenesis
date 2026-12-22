# Review Checklist: MG-1311 continuation marks and erased-draft list

**Purpose**: Requirements quality for the origin rule, erase-list timing, privacy, replay and splits before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Origin rule (AC-1)

- [ ] CHK001 Is the rule for kept against new defined by a recorded fact rather than a guess? [Clarity, Spec FR-001]
- [ ] CHK002 Are the no-switch and unreadable-origin cases defined? [Coverage, Spec FR-002, US1 scenarios 2-3]
- [ ] CHK003 Is the label for a kept part defined, including mocks? [Clarity, Spec Clarifications Q3, Edge Cases]

## Erase list (AC-2)

- [ ] CHK004 Is the order "find first, then erase" required? [Clarity, Spec FR-003, Edge Cases]
- [ ] CHK005 Is "holds the words" defined exactly, with the drafts searched named? [Clarity, Spec Clarifications Q2, FR-003]
- [ ] CHK006 Is the empty-list case given its own notice? [Coverage, Spec US2 scenario 2]
- [ ] CHK007 Is the list required to survive a reopen? [Completeness, Spec FR-004, US2 scenario 3]

## Privacy and replay

- [ ] CHK008 Is the stored list forbidden to hold the words? [Privacy, Spec FR-003, SC-002]
- [ ] CHK009 Is old data (entries erased earlier, older candidates) required to give the old views? [Replay, Spec FR-005, Edge Cases]
- [ ] CHK010 Are the views required to send nothing, switch nothing and change no music? [Safety, Spec FR-006, Edge Cases]

## Scope

- [ ] CHK011 Are the two ACs proposed as separate splits, with the GUI parts split out? [Scope, Spec Assumptions, FR-007]
- [ ] CHK012 Is the pending AC text flagged for confirmation? [Assumption, Spec Assumptions]
- [ ] CHK013 Does each AC name its planted fault? [Acceptance, Spec US1 scenario 4, US2 scenario 4, SC-003]
