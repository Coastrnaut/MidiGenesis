# Upgrade Consent Checklist: Ask before an older song is upgraded

**Purpose**: Judge whether the requirements about consent before the upgrade are complete, clear and consistent
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Ownership**: an outside reader ticks. `[x]` means that the requirement text meets the item, not that the code works.

## Requirement Completeness

- [ ] CHK001 Is it specified that the question comes before anything in the song file changes, for every way to open a song? [Completeness, Spec §FR-001, FR-004]
- [ ] CHK002 Are the studio's ways to open a song folder listed with their source, so that a missing one would be noticed? [Completeness, research.md R2]
- [ ] CHK003 Are the exact words of the question, its two answers and the later messages written down? [Completeness, Spec §Owner texts W1 to W4]
- [ ] CHK004 Is it specified which commands write the line and which don't? [Completeness, Spec §FR-008, User Story 2]
- [ ] CHK005 Are both ways back, and what the copy doesn't hold, required in the guide? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK006 Is "unchanged" defined, with the files that may appear with any opening? [Clarity, Spec §Clarifications, Assumptions]
- [ ] CHK007 Is the default answer defined for Enter, Esc and closing the question? [Clarity, Spec §FR-003, US1 scenario 4]
- [ ] CHK008 Does the question say in plain words what is lost, and which folder holds the copy? [Clarity, Spec §FR-002, W1]
- [ ] CHK009 Is it clear why the question names a folder and the command line the exact copy? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK010 Do the order of the questions and the list of songs that aren't asked about agree? [Consistency, Spec §FR-006, Clarifications, Edge Cases]
- [ ] CHK011 Do "exit codes and output unchanged" and the new line agree, also for `--json`? [Consistency, Spec §FR-008, SC-004]
- [ ] CHK012 Do the texts W2 and W3 agree with what really happened after Don't open? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK013 Can "asked first" and "unchanged" be measured without judgement? [Measurability, Spec §SC-001, SC-002]
- [ ] CHK014 Is a failure of the tests on the code before the feature required? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is it specified what happens when nobody can be asked? [Coverage, Spec §FR-007, W4]
- [ ] CHK016 Are a damaged older song, a song held by another program, an empty song file and a check that can't run covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is it specified what happens when the copy can't be made after the answer yes? [Exception Flow, Spec §FR-010, US1 scenario 7]
- [ ] CHK018 Is it specified what becomes of another song with unsaved changes in the window? [Coverage, Spec §US1 scenario 5]

## Dependencies & Assumptions

- [ ] CHK019 Are the things that are not part of the feature named (already upgraded songs, a read-only opening, new formats)? [Assumption, Spec §Assumptions]

## Notes

- The boxes stay open until an outside reader's written report names the item (TICK-RULE.md).
