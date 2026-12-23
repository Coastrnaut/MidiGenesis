# Owner's Rule and Send Safety Checklist: Write works in a song made from an AI chart (MG-4447)

**Purpose**: Unit tests for the requirements of the exception to the owner's MG-3573 rule and of the refusal before the send
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/own-run-line.md)

**Ownership**: `[x]` means a reviewer found the requirement quality sufficient; it says nothing about the code. The author
leaves every box open (lead, 2026-12-23); the author's own reading is in the notes.

## Scope of the exception

- [ ] CHK001 - Is "the run's own draft line" defined so that a line made by hand or by another run with the same name is excluded? [Clarity, Spec §Clarifications, §FR-001]
- [ ] CHK002 - Is it specified that the exception covers only the AI-notes rule and that locks, stale base, read-only and scope checks stay unchanged? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the end of the exception defined (once the line holds anything but the copy of the open song)? [Clarity, Spec §FR-002, §FR-003]
- [ ] CHK004 - Is it stated which kind of change and which actor the exception admits (the run writer's store only)? [Completeness, Spec §FR-002, Contract]
- [ ] CHK005 - Are the main line and lines without a matching mark named explicitly as still protected? [Coverage, Spec §FR-003, §US3]
- [ ] CHK006 - Is the treatment of an old run's line without a mark specified (refused before the send, never after)? [Edge Case, Spec §Edge Cases]

## Who may mark

- [ ] CHK007 - Is it specified that only the person, in an interactive program, makes a marked line? [Completeness, Spec §Clarifications, §FR-001]
- [ ] CHK008 - Is it specified that a mark can't be added to a line that already exists? [Completeness, Spec §FR-001]
- [ ] CHK009 - Is the refusal for a script or agent that tries to mark a line given a stated outcome? [Coverage, Spec §US3 4, Contract]
- [ ] CHK010 - Is the mark's persistence across close and reopen stated? [Assumption, Spec §Assumptions]

## Refusal before the send

- [ ] CHK011 - Are "zero provider starts" and "zero requests" both stated as measurable outcomes of a refused Write? [Measurability, Spec §SC-002]
- [ ] CHK012 - Is it specified what the person sees before Send (reason in words, Send off)? [Clarity, Spec §FR-004]
- [ ] CHK013 - Is the repeat of the check right before the send specified, with nothing sent or booked when it fails? [Completeness, Spec §FR-005, §US2 3]
- [ ] CHK014 - Are the refusals that can only come after the answer (an unreadable chart, a decline) separated from those refused before? [Clarity, Spec §Assumptions]
- [ ] CHK015 - Are the refused cases listed (locked material, read-only song, foreign or unmarked line, head moved)? [Coverage, Spec §Clarifications, §US2]

## Routes, repair, Apply and Discard

- [ ] CHK016 - Is it required that both routes (Claude API, Claude Code) behave the same? [Consistency, Spec §FR-008, §US1 6]
- [ ] CHK017 - Is the repair request in a song made from an AI chart covered by a scenario, and is its storage model stated? [Coverage, Spec §FR-007, §US1 5, §Assumptions]
- [ ] CHK018 - Are Apply's and Discard's results on the main line stated byte for byte? [Measurability, Spec §US1 1-3, §SC-001]
- [ ] CHK019 - Is the empty-song path required to stay as today, with one send? [Consistency, Spec §FR-009, §US1 4]

## Planted faults and verification

- [ ] CHK020 - Are the three planted faults named with what each must be caught by? [Completeness, Spec §SC-004]
- [ ] CHK021 - Is it stated that the earlier tests of the brief part on an empty song still pass? [Coverage, Spec §SC-005]
- [ ] CHK022 - Is it stated that no request is resent automatically and that no route is switched silently by the new refusal? [Completeness, Spec §FR-004, Constitution III]

## Notes

- `/speckit-implement` reads the checklist state and never changes markers.
- The author's reading (not a tick):
  - CHK001-022 are met by the cited sections.
  - CHK022: FR-004 now says it in words (no later resend by itself, no switch of route or provider).
  - CHK017: research R3 finds that the repair keeps a candidate, not a version; the spec's assumption says the same.
