# Kept Answers Checklist: Kept Claude Code answers are listed after a restart

**Purpose**: Quality of the requirements about finding answers, privacy, and an honest list
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist belongs to the outside judge. `[x]` means that the requirement is well written, not that it is built.

## Requirement Completeness

- [ ] CHK001 Is it specified which stored files are answers and which are not? [Completeness, Spec §FR-002, Contract 2]
- [ ] CHK002 Are the details of an entry defined when the record is missing? [Completeness, Spec §US2-5]
- [ ] CHK003 Is the empty state defined, and told apart from a folder that can't be read? [Completeness, Spec §US1-4, §US3-2]

## Requirement Clarity

- [ ] CHK004 Is each kind of entry defined by a rule with one result? [Clarity, Data model "Kind"]
- [ ] CHK005 Is "the text that arrived" defined exactly for raw output? [Clarity, Contract 5]
- [ ] CHK006 Are the words "this song", "no saved song" and "another song" defined, also for the window New song with AI? [Clarity, Spec "Visible wording"]

## Requirement Consistency

- [ ] CHK007 Do the rules for two files of one call agree between the clarification, the scenario and the contract? [Consistency, Spec §US2-4, Contract 4]
- [ ] CHK008 Is the missing Delete consistent with the ledger text and with the owner's open question? [Consistency, Spec "Input", §Overlap]
- [ ] CHK009 Do the requirements agree with the guide's statement of what is kept? [Consistency, Spec §FR-010]

## Privacy and Money

- [ ] CHK010 Is it stated that nothing new is stored and nothing is sent? [Coverage, Spec §FR-006]
- [ ] CHK011 Is it stated what happens to an answer that the person deleted while its raw output stayed? [Edge Case, Spec "Edge Cases"]
- [ ] CHK012 Does the spec avoid saying that an answer was paid when the studio can't know it? [Clarity, Spec "Assumptions"]
- [ ] CHK013 Is a record that points outside its folder covered? [Edge Case, Spec §FR-007, Contract 3]

## Acceptance Criteria Quality

- [ ] CHK014 Has every scenario a test and a planted fault that would turn it red? [Measurability, Spec "Acceptance and planted faults"]
- [ ] CHK015 Can "in at most three steps" and "byte for byte" be measured? [Measurability, Spec §SC-001, §SC-004]

## Dependencies

- [ ] CHK016 Is it clear what each neighbouring feature owns, also if answers stop being kept as plain files? [Dependency, Spec §Overlap]
