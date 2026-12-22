# Reopen Requirements Quality Checklist: MG-1638

**Purpose**: Unit tests for the requirements of the broken-draft reopen report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "draft" defined so that a reader can tell it from a draft branch? [Clarity, Spec §Input, Assumptions]
- [ ] CHK002 - Are all four draft states and their meaning listed? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK003 - Is "the first error" defined when there are several? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is the version the person hears named in the report, by a stable number? [Completeness, Spec §FR-003]

## Consistency and Coverage

- [ ] CHK005 - Is it stated that reopen never compiles the draft into the song, plays, exports or commits it? [Coverage, Spec §FR-004]
- [ ] CHK006 - Is a read-only reopen (another instance editing) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK007 - Is the damaged-draft case kept separate from "no draft" so damage is not hidden? [Consistency, Spec §Story 1 scenario 3, Plan §research R2]
- [ ] CHK008 - Are the song kinds the feature covers named (workspace vs classic .mgproj)? [Coverage, Spec §Assumptions]

## Acceptance and Replay

- [ ] CHK009 - Are SC-001..SC-004 checkable with planted workspaces and no listening? [Measurability, Spec §Success Criteria]
- [ ] CHK010 - Is it stated that stored workspaces gain no field and open unchanged without a draft? [Coverage, Spec §FR-005, §FR-007, Edge Cases]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
