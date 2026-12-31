# Payment Checklist: factory rerun asks before it pays again for a song that a usage limit stopped (MG-5423)

**Purpose**: Review whether the requirements rule out a second payment without a yes, and whether the message and the one shared rule are clear enough to build and test
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that a reader who did not write this specification found the requirement good enough. It says nothing about the code.

## No second payment without a yes

- [ ] CHK001 Is it defined for every number of answers (none, one or more, not known) whether a yes is needed? [Completeness, Spec §FR-001, §FR-006]
- [ ] CHK002 Is "nothing is sent" spelled out as sends, program starts and new tries? [Clarity, Spec §FR-001, §SC-001]
- [ ] CHK003 Is it stated for how many starts and songs one yes counts? [Clarity, Spec Key Entities, Clarifications]
- [ ] CHK004 Is the case covered that the folder changes between the look and the start? [Edge Case, Spec §FR-004, US2 scenario 2]
- [ ] CHK005 Is it stated what happens to the yes when the start fails before the send? [Edge Case]
- [ ] CHK006 Are the refusals that `--pay-again` must not lift named? [Coverage, Spec Edge Cases]

## The message

- [ ] CHK007 Are all parts of the message listed: limit, number of answers, what was paid for, files with folder, nothing sent? [Completeness, Spec §FR-002, contract]
- [ ] CHK008 Is the wording fixed for "not known", so that it claims no payment that nobody can prove? [Clarity, contract]
- [ ] CHK009 Is it stated what the message says when answers had come without any text? [Edge Case]
- [ ] CHK010 Can SC-004 be judged from the message alone? [Measurability, Spec §SC-004]

## One rule

- [ ] CHK011 Are all programs and ways of starting a rerun named to which the rule applies? [Coverage, Spec §FR-004]
- [ ] CHK012 Do the requirements agree with MG-4745 (the studio's question) and MG-4409 (songs without a known end)? [Consistency, research R3, R4]
- [ ] CHK013 Is the order fixed in which this refusal and its neighbours speak? [Consistency, contract]
- [ ] CHK014 Is it stated that runs and interleaved batches don't change, and can that be tested? [Coverage, Spec §FR-007]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change it.
