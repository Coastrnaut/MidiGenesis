# Refusals Checklist: Refusals and tables without a test (MG-4203)

**Purpose**: Are the requirements for the refusals and for the table's own statement complete and clear enough to be tested?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader who did not write the specification found the requirement good enough. It does not mean that the work is done.

## Requirement Completeness

- [x] CHK001 Is the refusal stated for each state of the song (locked, locked after the start, read-only) and for all and for some changes accepted? [Completeness, Spec §FR-001 to FR-004] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): US1/1 to 5 (spec.md:53-62) and FR-001 to FR-004 cover locked, locked after the start and read-only, each with all and with some accepted.
- [x] CHK002 Are both ways in which a proposal can break a lock stated? [Completeness, Spec §Clarifications, §FR-001] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Clarification spec.md:38-39 and FR-001 (92-93).
- [x] CHK003 Is it stated what the table has to say about its retired check: that it is not run, since when, by which commit, and what replaced it? [Completeness, Spec §FR-005] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-005 spec.md:98-99, all four things.
- [x] CHK004 Is it stated what happens with the differences that the comparison finds? [Completeness, Spec §FR-006] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-006 spec.md:100-101: listed by name, no row changed.

## Requirement Clarity

- [x] CHK005 Is "nothing is written" defined by something that can be compared before and after? [Clarity, Spec §SC-001] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-001 spec.md:112-113: the song and the number of stored events.
- [x] CHK006 Is it clear why a walk normally ends as out of date and not as locked? [Clarity, Spec §Clarifications] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Clarification spec.md:28-30.
- [x] CHK007 Is it clear which code a person gets when only some changes are accepted on a locked part? [Clarity, Spec §FR-002] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-002 spec.md:94-95 and the clarification 36-37.

## Requirement Consistency

- [x] CHK008 Do scenarios, requirements and contract name the same code for the same state? [Consistency, Spec §FR-001 to FR-004] -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-002 left out that the walk is up to date, so an older walk would get review.walk.revalidate where FR-004, US1/3 and the contract ask for ws.service.stale; FR-002 now starts "For a walk that is up to date with the song"; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 302): repaired with its sentence; open until a reader has seen the repair (gate 4c review 2026-12-25: second look at the repair: met, FR-001..FR-004, US1 scenarios 1-5 and the contract table agree: up-to-date walk with all accepted gives ws.service.locked, partly accepted gives review.walk.revalidate, older than the lock gives ws.service.stale, read-only gives ws.service.read_only after a broken lock's revalidate)
- [x] CHK009 Does the decision not to register the check again agree with the ledger's second criterion? [Consistency, Spec §Clarifications] -> yes since ruling 576 (AC-2 now asks since when, by which commit, that nothing replaced it, and a gate test that keeps those sentences true); independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, section "MG-4203 CHK009", sha256 70e3f89516, read at ee3f57000f; governance.dispositions_note no. 3618 Passed in gate 38 (run 20261231T112840Z). Before that ruling: wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): the ledger's AC-2 second half asks for the entry that replaced the check and that the table no longer names it; nothing replaced it and dispositions.json:3653, 3665 still name it. NOT repaired: the lead does not accept a smaller AC-2/AC-3 unseen; both texts went to the lead side by side; open (decision) -> undecidable, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): A decision, not a text: the ledger's AC-2 asks for an entry that replaced the check, and spec.md:31-32 and FR-005 say that nothing replaced it. The lead has kept both texts open; nothing was repaired that could be judged. (gate 4c review 2026-12-25: open, still a lead decision on the ledger's AC-2 (nothing replaced the check); no text to judge)

## Acceptance Criteria Quality

- [x] CHK010 Is there a planted fault for the lock and for the read-only refusal, with the scenarios that have to fail? [Measurability, Spec §SC-002] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-002 spec.md:114.
- [x] CHK011 Can the completeness of the list of differences be checked by adding up? [Measurability, Spec §SC-004] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-004 spec.md:116: the counts add up to the rows and to the registered tests.

## Scenario and Edge Case Coverage

- [x] CHK012 Is a case stated in which a lock is there but not in the way? [Coverage, Spec §Edge Cases] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Edge case spec.md:83-84.
- [x] CHK013 Is it stated that the same walk works again once the song can be written? [Coverage, Recovery, Spec §US1] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): US1/5 spec.md:62.

## Dependencies and Assumptions

- [x] CHK014 Is it said whether a person can reach the walk today, and which entry would bring a way? [Assumption, Spec §Assumptions] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Assumptions spec.md:120-121: no screen and no command, MG-4231 is to bring both.
- [x] CHK015 Is it said that the table's other rows stay and who decides about the table? [Boundary, Spec §Clarifications] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Clarification spec.md:33-35.
