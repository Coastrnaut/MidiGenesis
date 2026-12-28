# Stored Recording Checklist: A recording that waits survives a crash

**Purpose**: Requirements quality, with weight on privacy, recovery and the wrong song
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Review Ownership**: The boxes belong to the reviewer. `[x]` means that the requirement is written well enough, not that it is built.

## Privacy

- [ ] CHK001 Are the ways of storing named with their risks, and is it clear who decides? [Completeness, Spec §D1-D3]
- [ ] CHK002 Is the stored content listed in full, and what is not stored? [Completeness, Spec §FR-003]
- [ ] CHK003 Is it specified how long a stored recording stays when nobody decides? [Clarity, Spec §D2]
- [ ] CHK004 Is it defined that the guide's sentence waits for the owner's yes? [Consistency, Spec §FR-014]
- [ ] CHK005 Are the limits of deleting (backups, snapshots) written down? [Coverage, Spec §Limits]

## Recovery

- [ ] CHK006 Is "stored before the review is shown" measurable for a crash and for a power cut? [Measurability, Spec §FR-001, SC-001]
- [ ] CHK007 Is the moment of removal after Keep defined for a song in a folder, a single file and an unsaved song? [Clarity, Spec §FR-005]
- [ ] CHK008 Is the difference from the lead's sentence "Keep removes the stored copy" named? [Conflict, Spec §Clarifications]
- [ ] CHK009 Are requirements defined for a copy that can't be written, read or deleted? [Coverage, Spec §FR-010, FR-011, US3/4]
- [ ] CHK010 Is the time at the end of the session limited by a number? [Measurability, Spec §FR-007]

## The right song

- [ ] CHK011 Is "its song" defined for a moved, a copied and a renamed song? [Clarity, Spec §Clarifications, Edge Cases]
- [ ] CHK012 Is "its track" defined when a crash took edits of that track? [Clarity, Spec §FR-008]
- [ ] CHK013 Are requirements for a second running window defined? [Coverage, Spec §FR-009]
- [ ] CHK014 Is the order with the other questions at opening defined? [Consistency, Spec §FR-004]
- [ ] CHK015 Is the way back for a song that was never saved defined? [Coverage, Spec §US5/2]

## Consistency

- [ ] CHK016 Do the requirements agree with MG-4461, MG-5279 and MG-4499, and is the changed sentence of MG-522 written out? [Consistency, Spec §FR-015, SC-006]
- [ ] CHK017 Is it said what is not covered (a recording that still runs)? [Coverage, Spec §Limits]
