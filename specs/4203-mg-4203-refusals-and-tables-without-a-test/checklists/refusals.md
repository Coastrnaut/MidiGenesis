# Refusals Checklist: Refusals and tables without a test (MG-4203)

**Purpose**: Are the requirements for the refusals and for the table's own statement complete and clear enough to be tested?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader who did not write the specification found the requirement good enough. It does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Is the refusal stated for each state of the song (locked, locked after the start, read-only) and for all and for some changes accepted? [Completeness, Spec §FR-001 to FR-004]
- [ ] CHK002 Are both ways in which a proposal can break a lock stated? [Completeness, Spec §Clarifications, §FR-001]
- [ ] CHK003 Is it stated what the table has to say about its retired check: that it is not run, since when, by which commit, and what replaced it? [Completeness, Spec §FR-005]
- [ ] CHK004 Is it stated what happens with the differences that the comparison finds? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "nothing is written" defined by something that can be compared before and after? [Clarity, Spec §SC-001]
- [ ] CHK006 Is it clear why a walk normally ends as out of date and not as locked? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is it clear which code a person gets when only some changes are accepted on a locked part? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 Do scenarios, requirements and contract name the same code for the same state? [Consistency, Spec §FR-001 to FR-004] -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-002 left out that the walk is up to date, so an older walk would get review.walk.revalidate where FR-004, US1/3 and the contract ask for ws.service.stale; FR-002 now starts "For a walk that is up to date with the song"; open for a second look
- [ ] CHK009 Does the decision not to register the check again agree with the ledger's second criterion? [Consistency, Spec §Clarifications] -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): the ledger's AC-2 second half asks for the entry that replaced the check and that the table no longer names it; nothing replaced it and dispositions.json:3653, 3665 still name it. NOT repaired: the lead does not accept a smaller AC-2/AC-3 unseen; both texts went to the lead side by side; open (decision)

## Acceptance Criteria Quality

- [ ] CHK010 Is there a planted fault for the lock and for the read-only refusal, with the scenarios that have to fail? [Measurability, Spec §SC-002]
- [ ] CHK011 Can the completeness of the list of differences be checked by adding up? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is a case stated in which a lock is there but not in the way? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is it stated that the same walk works again once the song can be written? [Coverage, Recovery, Spec §US1]

## Dependencies and Assumptions

- [ ] CHK014 Is it said whether a person can reach the walk today, and which entry would bring a way? [Assumption, Spec §Assumptions]
- [ ] CHK015 Is it said that the table's other rows stay and who decides about the table? [Boundary, Spec §Clarifications]
