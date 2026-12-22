# Presentation Requirements Quality Checklist: MG-1643

**Purpose**: Unit tests for the requirements of the recovery listing, reopen branch, move history and dropped notes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Clarity

- [ ] CHK001 - Are "last verified version", "beside its original" and "missing later work" defined in checkable terms? [Clarity, Spec §Input, FR-001]
- [ ] CHK002 - Is the recognition rule for a section move stated so a reviewer can decide a case? [Clarity, Clarifications]
- [ ] CHK003 - Are the fields of a dropped-note report and its reason text specified? [Completeness, Spec §FR-006, Story 4]
- [ ] CHK004 - Are the reopen messages for found, archived and missing branches specified? [Completeness, Spec §FR-003, Story 2]

## Coverage and Safety

- [ ] CHK005 - Is it stated that recovery never replaces or changes the original or the copy? [Coverage, Spec §FR-002]
- [ ] CHK006 - Is it stated that reopening changes no head and leaves candidates pending? [Coverage, Spec §FR-004]
- [ ] CHK007 - Are unopenable copies, other song ids and two moves in one version addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Does each acceptance item say which song kinds it covers? [Coverage, Spec §Edge Cases]

## Acceptance and Replay

- [ ] CHK009 - Are SC-001..SC-004 countable on planted songs, one per acceptance test? [Measurability, Spec §Success Criteria]
- [ ] CHK010 - Is it stated that stored songs and patches replay with identical music and that existing outputs keep their meaning? [Consistency, Spec §FR-007, Clarifications]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
