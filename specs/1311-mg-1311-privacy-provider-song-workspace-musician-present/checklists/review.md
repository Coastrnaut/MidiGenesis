# Review Checklist: MG-1311 continuation marks and erased-draft list

**Purpose**: Requirements quality for the origin rule, erase-list timing, privacy, replay and splits before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Origin rule (AC-1)

- [x] CHK001 Is the rule for kept against new defined by a recorded fact rather than a guess? [Clarity, Spec FR-001] - met by FR-001 (recorded provider profile of each part).
- [x] CHK002 Are the no-switch and unreadable-origin cases defined? [Coverage, Spec FR-002, US1 scenarios 2-3] - met by FR-002 and US1 scenarios 2-3; Edge Cases now also cover a task switched back to a provider after going offline (marks follow each part's own origin).
- [x] CHK003 Is the label for a kept part defined, including mocks? [Clarity, Spec Clarifications Q3, Edge Cases] - met by Clarifications Q3 and Edge Cases (mock label).

## Erase list (AC-2)

- [x] CHK004 Is the order "find first, then erase" required? [Clarity, Spec FR-003, Edge Cases] - met by FR-003 (first find, then erase) and Edge Cases (only at the moment of the delete).
- [x] CHK005 Is "holds the words" defined exactly, with the drafts searched named? [Clarity, Spec Clarifications Q2, FR-003] - met by Clarifications Q2 and FR-003 (exact bytes of the description, every saved draft, every branch).
- [x] CHK006 Is the empty-list case given its own notice? [Coverage, Spec US2 scenario 2] - met by US2 scenario 2.
- [x] CHK007 Is the list required to survive a reopen? [Completeness, Spec FR-004, US2 scenario 3] - met by FR-004 and US2 scenario 3.

## Privacy and replay

- [x] CHK008 Is the stored list forbidden to hold the words? [Privacy, Spec FR-003, SC-002] - met by FR-003 (without the words) and SC-002 (0 bytes).
- [x] CHK009 Is old data (entries erased earlier, older candidates) required to give the old views? [Replay, Spec FR-005, Edge Cases] - met by FR-005 and Edge Cases (old songs show no list; nothing recomputed).
- [x] CHK010 Are the views required to send nothing, switch nothing and change no music? [Safety, Spec FR-006, Edge Cases] - met by FR-006 and Edge Cases (read-only views).

## Scope

- [x] CHK011 Are the two ACs proposed as separate splits, with the GUI parts split out? [Scope, Spec Assumptions, FR-007] - met by Assumptions (1311a/b/c/d) and FR-007.
- [x] CHK012 Is the pending AC text flagged for confirmation? [Assumption, Spec Assumptions] - met by Assumptions (corrected AC text pending; FR-001..004 proposed).
- [x] CHK013 Does each AC name its planted fault? [Acceptance, Spec US1 scenario 4, US2 scenario 4, SC-003] - met by US1 scenario 4, US2 scenario 4 and SC-003.
