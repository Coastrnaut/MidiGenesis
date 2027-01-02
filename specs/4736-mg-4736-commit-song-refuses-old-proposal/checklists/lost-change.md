# Lost Change Checklist: commit_song refuses a proposal made on an older song (MG-4736)

**Purpose**: Unit tests for the requirements on refusing an older proposal, its words, the kept proposal and the other commit paths
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: every box belongs to a reviewer who did not write the specification. `[x]` means the requirement is written well
enough; it does not mean that the code is done.

## Requirement Completeness

- [x] CHK001 Is it specified which two revisions are compared, and that the caller's own named revision does not decide it? [Completeness, Spec §FR-001]
- [ ] CHK002 (open again 2026-12-31: the text in the product is MG-4670's, story 2 follows it) Are all parts of the refusal's text listed (both revisions, nothing changed, what to do next)? [Completeness, Spec §FR-002]
- [x] CHK003 Is it specified what stays unchanged after a refusal: song, history and proposal? [Completeness, Spec §FR-003]
- [x] CHK004 Is a list of all other commit paths required, with the question to be answered for each? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is "older" defined as "made on another revision than the song's current one"? [Clarity, Spec §FR-001]
- [x] CHK006 Is the refusal's code named, and is it an existing one? [Clarity, Spec §FR-002]
- [x] CHK007 Is the order of the refusals clear when several apply? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do the requirements agree with MG-3757 FR-004, which this feature completes? [Consistency, Spec §Background]
- [x] CHK009 Is keeping the refused proposal consistent with the session's limit of proposals? [Consistency, Spec §Edge Cases]
- [x] CHK010 Do the assumptions on unchanged tool descriptions agree with what the descriptions promise today? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 Can every success criterion be decided by a planted case? [Measurability, Spec §SC-001 to §SC-004]
- [x] CHK012 Is the fault to put back described so that the red test proves the comparison and nothing else? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the way forward covered as a scenario of its own, ending with both changes in the song? [Coverage, Spec §User Story 2]
- [x] CHK014 Are the second commit of the same proposal and the repeated refused call told apart? [Coverage, Spec §Edge Cases]
- [x] CHK015 Is the ordinary single proposal covered, so that the refusal cannot be too wide? [Coverage, Spec §FR-004]
- [x] CHK016 Is a session that may only propose covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK017 Is it stated why no stored song needs repair? [Assumption, Spec §Assumptions]
- [x] CHK018 Is it stated what happens with weaker spots found in other paths? [Assumption, Spec §Assumptions]

## Whole songs sent by the caller

- [ ] CHK019 Is it clear for which routes the program knows the version that a song was made from, and for which it cannot? [Clarity, Spec §FR-006]
- [x] CHK020 Is the remaining limit stated as a limit, with its effect and the way back? [Completeness, Spec §Assumptions]
