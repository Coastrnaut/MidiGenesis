# Reopen Requirements Quality Checklist: MG-1638

**Purpose**: Unit tests for the requirements of the broken-draft reopen report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "draft" defined so that a reader can tell it from a draft branch? [Clarity, Spec §Input, Assumptions] — Met: Input reading plus Assumptions (fixed in review: draft branches excluded).
- [x] CHK002 - Are all four draft states and their meaning listed? [Completeness, Spec §FR-001, Clarifications] — Met: FR-001 lists none/compiles/broken/unreadable; clarification 1 and Story 1 scenario 3 give their meaning.
- [x] CHK003 - Is "the first error" defined when there are several? [Clarity, Spec §FR-002] — Met: FR-002 and clarification 2: lowest line then column, errors only.
- [x] CHK004 - Is the version the person hears named in the report, by a stable number? [Completeness, Spec §FR-003] — Met: FR-003: the accepted version's sequence number.

## Consistency and Coverage

- [x] CHK005 - Is it stated that reopen never compiles the draft into the song, plays, exports or commits it? [Coverage, Spec §FR-004] — Met: FR-004.
- [x] CHK006 - Is a read-only reopen (another instance editing) covered? [Edge Case, Spec §Edge Cases] — Met: Edge Cases: read-only reopen shows the same report and writes nothing.
- [x] CHK007 - Is the damaged-draft case kept separate from "no draft" so damage is not hidden? [Consistency, Spec §Story 1 scenario 3, Plan §research R2] — Met: Story 1 scenario 3 and research R2 (unreadable is its own state).
- [x] CHK008 - Are the song kinds the feature covers named (workspace vs classic .mgproj)? [Coverage, Spec §Assumptions] — Met: Assumptions: workspace songs only; classic .mgproj has no checkpoint draft.

## Acceptance and Replay

- [x] CHK009 - Are SC-001..SC-005 checkable with planted workspaces and no listening? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004 are state, hash and count checks on planted workspaces; SC-005 counts notices in the window.
- [x] CHK010 - Is it stated that stored workspaces gain no field and open unchanged without a draft? [Coverage, Spec §FR-005, §FR-007, Edge Cases] — Met: FR-005, FR-007 and Edge Cases (no field, unchanged open).

## Added 2026-12-31 (for the independent reader)

- [ ] CHK011 - Is it defined when a saved text that equals an applied plan counts as unsaved, and how the two are compared? [Clarity, Spec §FR-008]
- [ ] CHK012 - Is it stated where and how often the studio says it, and when that notice ends? [Completeness, Spec §FR-009, Edge Cases]
- [ ] CHK013 - Are the requirements for the editor's text after a switch of branch complete, the read-only song included? [Coverage, Spec §FR-010, Clarifications]
- [ ] CHK014 - Is the border to MG-4743 (damaged stored bytes) named? [Consistency, Spec §Edge Cases]

- [ ] CHK015 - Is it stated what the notices do at a switch of branch, when the branch in front is chosen again, and when the editor keeps a typed text? [Completeness, Spec §FR-009, Edge Cases, Clarifications]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
