# Upgrade Consent Checklist: Ask before an older song is upgraded

**Purpose**: Judge whether the requirements about consent before the upgrade are complete, clear and consistent
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Ownership**: an outside reader ticks. `[x]` means that the requirement text meets the item, not that the code works.

## Requirement Completeness

- [x] CHK001 Is it specified that the question comes before anything in the song file changes, for every way to open a song? [Completeness, Spec §FR-001, FR-004] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK002 Are the studio's ways to open a song folder listed with their source, so that a missing one would be noticed? [Completeness, research.md R2] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK003 Are the exact words of the question, its two answers and the later messages written down? [Completeness, Spec §Owner texts W1 to W4] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK004 Is it specified which commands write the line and which don't? [Completeness, Spec §FR-008, User Story 2] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK005 Are both ways back, and what the copy doesn't hold, required in the guide? [Completeness, Spec §FR-009] (judge-5235.md part 4, read at fa4abd93f4)

## Requirement Clarity

- [x] CHK006 Is "unchanged" defined, with the files that may appear with any opening? [Clarity, Spec §Clarifications, Assumptions] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK007 Is the default answer defined for Enter, Esc and closing the question? [Clarity, Spec §FR-003, US1 scenario 4] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK008 Does the question say in plain words what is lost, and which folder holds the copy? [Clarity, Spec §FR-002, W1] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK009 Is it clear why the question names a folder and the command line the exact copy? [Clarity, Spec §Clarifications] (judge-5235.md part 4, read at fa4abd93f4)

## Requirement Consistency

- [x] CHK010 Do the order of the questions and the list of songs that aren't asked about agree? [Consistency, Spec §FR-006, Clarifications, Edge Cases] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK011 Do "exit codes and output unchanged" and the new line agree, also for `--json`? [Consistency, Spec §FR-008, SC-004] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK012 Do the texts W2 and W3 agree with what really happened after Don't open? [Consistency, Spec §FR-005] (judge-5235.md part 4, read at fa4abd93f4)

## Acceptance Criteria Quality

- [ ] CHK013 Can "asked first" and "unchanged" be measured without judgement? [Measurability, Spec §SC-001, SC-002]
- [x] CHK014 Is a failure of the tests on the code before the feature required? [Measurability, Spec §SC-005] (judge-5235.md part 4, read at fa4abd93f4)

## Scenario and Edge Case Coverage

- [x] CHK015 Is it specified what happens when nobody can be asked? [Coverage, Spec §FR-007, W4] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK016 Are a damaged older song, a song held by another program, an empty song file and a check that can't run covered? [Edge Case, Spec §Edge Cases] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK017 Is it specified what happens when the copy can't be made after the answer yes? [Exception Flow, Spec §FR-010, US1 scenario 7] (judge-5235.md part 4, read at fa4abd93f4)
- [x] CHK018 Is it specified what becomes of another song with unsaved changes in the window? [Coverage, Spec §US1 scenario 5] (judge-5235.md part 4, read at fa4abd93f4)

## Dependencies & Assumptions

- [x] CHK019 Are the things that are not part of the feature named (already upgraded songs, a read-only opening, new formats)? [Assumption, Spec §Assumptions] (judge-5235.md part 4, read at fa4abd93f4)

## Notes

- A box is ticked only from an outside reader's written report that names the item (TICK-RULE.md). Source: `C:/GIT/MidiGenesis-tmp/judge-5235.md`,
  read at fa4abd93f4.
- Open: CHK013 (not met then; SC-002 was corrected since and waits for the second look).
