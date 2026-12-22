# Portability Requirements Quality Checklist: MG-1832

**Purpose**: Unit tests for the requirements of the archive cross-machine round trip
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity and Completeness

- [ ] CHK001 - Is "another machine" defined in a way a test can reproduce? [Clarity, Spec §Assumptions]
- [ ] CHK002 - Is the compared "score hash" named precisely (which value, which versions)? [Clarity, Clarifications, FR-001]
- [ ] CHK003 - Are the refused manifest cases (missing, zero, newer) each specified with their outcome? [Completeness, Spec §FR-002, Edge Cases]
- [ ] CHK004 - Is it stated what already exists on main and what is new? [Completeness, Spec §Input]

## Coverage

- [ ] CHK005 - Is "nothing created" on refusal stated as a requirement? [Coverage, Spec §FR-002]
- [ ] CHK006 - Are all branch heads covered, not only main? [Coverage, Spec §FR-001, Story 1]
- [ ] CHK007 - Is the song-kind scope stated? [Coverage, Spec §Edge Cases]
- [ ] CHK008 - Is the no-network rule stated? [Coverage, Spec §FR-004]

## Acceptance

- [ ] CHK009 - Are SC-001..SC-003 countable in one test run? [Measurability, Spec §Success Criteria]
- [ ] CHK010 - Is the test-only nature and what happens if a fault is found stated? [Scope, Spec §Assumptions, Plan Constraints]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
