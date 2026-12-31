# Same Music Checklist: One plan is the same music through every door

**Purpose**: Check the quality of the requirements for equal notes at every door and for songs that must not change
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to its reviewer. `[x]` means that the reviewer finds the requirement well written; it does not
mean that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Are all doors that turn a plan into a new song named? [Completeness, Spec §FR-002]
- [x] CHK002 (g34d) Is it specified what the answer names for each repair? [Completeness, Spec §FR-003]
- [x] CHK003 (g34d) Is the opening of a changed file covered as well as the first opening? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 (g34d) Is "the same notes" given a condition for switches and seed? [Clarity, Spec §FR-002]
- [x] CHK005 (g34d) Is it clear when the new field is absent? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK006 (g34d) Does "no stored song changes" agree with the new revision id of an opened plan with a stuck line? [Consistency, Spec §FR-005, §Assumptions]
- [x] CHK007 (g34d) Is the case of a person who turned the guard off at another door settled? [Conflict, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK008 (g34d) Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [x] CHK009 (g34d) Is the evidence for "no golden song changes" stated, with what remains to be shown by a build? [Assumption, Spec §SC-004]
