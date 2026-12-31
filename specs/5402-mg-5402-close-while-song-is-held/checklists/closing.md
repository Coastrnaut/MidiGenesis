# Closing Requirements Checklist: Closing answers within a few seconds while another program holds the song

**Purpose**: quality of the requirements about closing: nothing lost, order, waits, tests
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Ownership**: for the independent reader. `[x]` means that the reader found the requirement well written, not that the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all steps that write to the song at closing listed, with their order? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is it stated what happens to each later write once the shared waiting time is used up? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is it stated what counts as waiting and what doesn't, including a save that was already on its way? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK004 - Is it stated for every answer of a question when the waiting time starts fresh? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Are "5 s", "0.25 s" and "at most" given for sums or for single writes without doubt? [Clarity, Spec §FR-001, §FR-005]
- [ ] CHK006 - Is it clear which saves count as automatic saves? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 - Do FR-005 (brief tries) and FR-006 (an arriving answer keeps 5 s) fit together without a contradiction? [Consistency, Spec §FR-005, §FR-006]
- [ ] CHK008 - Do the numbers in the ledger's AC-1 to AC-3 and in the success criteria agree, or is the difference explained? [Consistency, Spec §SC-001, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 - Can SC-001 and SC-004 be measured without relying on the speed of the machine? [Measurability, Spec §SC-001, §SC-004]
- [ ] CHK010 - Does each user story have a case that fails when its rule is missing? [Acceptance Criteria, Spec §User Scenarios]

## Edge Case Coverage

- [ ] CHK011 - Is the hold that ends after 5 s, but earlier than today's total, described with its consequence for the person? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Are the read-only song, the song without a folder and the end of the Windows session covered? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK013 - Is the limit named that a machine's pauses can last longer than asked for? [Assumption, Spec §Assumptions]
- [ ] CHK014 - Is it said that no words change, and how that is checked? [Traceability, Spec §FR-008, §SC-005]
