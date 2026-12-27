# Approval Order Checklist: A composer change that the song refuses stays waiting

**Purpose**: quality of the requirements for refusal, retry and the next change
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written, not that it is implemented.

## Requirement Completeness

- [x] CHK001 Is it stated which parts of a refused change stay the same (number, content, state, stored record)? [Completeness, Spec §FR-002] - FR-002 names number, content, state and the stored record
- [x] CHK002 Are the reasons for a refusal covered beyond locks (failed save, changed song, session cannot take it)? [Completeness, Spec §FR-002, §FR-004] - FR-002 "for whatever reason", FR-004 the session's own reasons, contract steps 1 to 3 list the codes
- [x] CHK003 Is the state of the session's own copy of the song after a refusal specified? [Completeness, Spec §FR-003] - FR-003: stays as it was
- [x] CHK004 Is it specified what a waiting plan of the lead composer does to the session after a refusal? [Completeness, Spec §FR-008] - FR-008 and story 1 scenario 3: still waits, no further role runs

## Requirement Clarity

- [x] CHK005 Is "after the song took it" clear for both forms of a song? [Clarity, Spec §FR-001] - the introduction explains both forms; story 1 scenarios 1 and 2 say what "took it" means: a version, or a changed song with an undo step
- [x] CHK006 Is it clear whether the list shows a refused change differently from one never approved? [Clarity, Spec §FR-002] - answered in Clarifications (no state of its own) and written into FR-002
- [x] CHK007 Is "holds nothing of the refused change" defined in a comparable way? [Clarity, Spec §SC-002] - SC-002 compares whole songs

## Requirement Consistency

- [x] CHK008 Do "still approvable" and "not applied because the song changed" after an unlock agree with each other? [Consistency, Spec §SC-001, Story 2 scenario 2] - was a contradiction; SC-001 now separates unchanged from changed music, and story 2 scenario 2 and the assumptions point to amendments 002 and 003 (Opened again and corrected 2026-12-23; right in the second reading of rechecks/round3-boxes-n.md: US2 scenario 2, SC-001 and both assumptions say what amendments 002 and 003 say; it agrees with MG-4044 FR-006 and the code of the approval.)
- [x] CHK009 Does the feature agree with MG-1590 about what is said when the session record itself cannot be saved? [Consistency, Assumption] - was missing; now an edge case that refers to MG-1590 unchanged
- [x] CHK010 Do the texts and codes in the contract agree with "as before" in the spec? [Consistency, Spec §FR-005, §FR-007] - contract steps 1 and 3 keep the texts of today; FR-007 covers the accepted case

## Scenario and Edge Case Coverage

- [x] CHK011 Is the reopened session addressed, including a change that was never stored with it? [Coverage, Edge Case] - was half stated; the edge case now also says why a locked change cannot be approved after reopening (research D6)
- [x] CHK012 Is the last step (the session records what the song took) covered if it fails? [Coverage, Exception Flow] - was only in research D3; now an edge case and contract step 4a
- [x] CHK013 Is a second approval of the same row after a failed save bounded to one stored version? [Coverage, Recovery, Spec §FR-006] - FR-006 and story 3 scenario 2: exactly one version
- [x] CHK014 Are both song forms named for each story, or the reason given why not? [Coverage, Spec §Story 3] - story 3 now says why it concerns song folders only; stories 1 and 2 hold for both

## Non-Functional and Acceptance Quality

- [x] CHK015 Are the rules on consent, resend and silent provider switch stated for the refusal? [Privacy, Spec §FR-008, Assumptions] - FR-008 and the last assumption
- [x] CHK016 Is the number of notices per attempt specified? [Clarity, Edge Cases] - one per attempt (edge case and contract)
- [x] CHK017 Is the planted fault defined together with the stories that must notice it? [Measurability, Spec §SC-003] - SC-003 names the old order and stories 1, 2 and 3

## Notes

- `/speckit-implement` reads these marks and does not change them.
