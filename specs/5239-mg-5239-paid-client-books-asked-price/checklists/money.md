# Money Checklist: The paid test client books what the answering model costs

**Purpose**: Are the requirements about money, the key ring file and the refusals complete, clear and free of contradictions?
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks. `[x]` means that the requirement is written well enough, not that the code is done. The author leaves every box open.

## Booking

- [x] CHK001 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Does the table say for every kind of answer (full usage, one count, no count, error, no name, unknown price) what is booked? [Completeness, Spec §FR-001]
- [x] CHK002 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Is it clear for each of the four books which worst case it uses, and why they can differ? [Clarity, Spec §FR-002]
- [x] CHK003 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Can no reading of the table lead to an amount below the real cost, apart from the closed list? [Consistency, Spec §FR-001, §FR-003]
- [x] CHK004 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is it said where the closed list stands, instead of a second list here? [Consistency, Spec §Assumptions]
- [x] CHK005 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Is the case "a cheaper model answers" decided on purpose, with its reason? [Coverage, Spec §US1.5]
- [x] CHK006 (`closeout/converge-5239-2.md` at 0699d74deb; this edge case is unchanged since) Is a price that holds only for short prompts covered? [Edge Case, Spec §Edge Cases]
- [x] CHK007 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is it said that old files stay as they are and are still accepted? [Coverage, Spec §FR-003, §Assumptions]

- [x] CHK029 (`closeout/converge-5239-2.md` at 0699d74deb; the text about it is unchanged since) Is it said for a dearer, a cheaper, an unknown and an unnamed answering model whether the run goes on, and why? [Completeness, Spec §FR-024, §Clarifications]
- [x] CHK030 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Is it clear at which price a single good count of another model is booked? [Clarity, Spec §FR-001]

## Key ring file

- [x] CHK008 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Are all programs that change the file named, and is each covered? [Completeness, Spec §FR-006]
- [x] CHK009 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Is the longest wait given as a number, with what happens after it for a person and for a paid run? [Clarity, Spec §FR-008]
- [x] CHK010 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is it defined which differences show an older copy, and which are a person's normal change? [Clarity, Spec §FR-009, §Clarifications]
- [x] CHK011 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Are the requirements clear for a key that is removed while its request is under way? [Coverage, Spec §Clarifications]
- [x] CHK012 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is it said what holds when an older program writes without the lock, and what can't be prevented? [Assumption, Spec §Assumptions]
- [x] CHK013 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is the order of secret and file given for a failure in between? [Exception Flow, Spec §FR-010]
- [x] CHK014 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Can "nothing is lost" be measured? [Measurability, Spec §SC-002]

- [x] CHK031 (`closeout/converge-5268.md` at c50f725a52) Is it said where an amount stands that can't be booked on the key, who books it later, and what happens when that fails too? [Exception Flow, Spec §FR-026, §FR-027]
- [x] CHK032 (`closeout/converge-5268.md` at c50f725a52) Is it said what a spend file of another share does that can't be read or is damaged, and what differs for the run's own share? [Coverage, Spec §FR-028, §Clarifications]
- [x] CHK033 (`closeout/converge-5239-2.md` at 0699d74deb; the text about the locks is unchanged since) Is the reach of the locks named, with the item that repairs its gap? [Assumption, Spec §Assumptions]

## Refusals before a key is read

- [x] CHK015 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Is "safe-looking option" defined well enough that two people make the same list? [Clarity, Spec §Background]
- [x] CHK016 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Are pairs of options covered, not only single ones? [Coverage, Spec §FR-015]
- [x] CHK017 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is it clear which command lines end by a refusal and which may run without a record, and that none of them reads a key? [Consistency, Spec §US3.1, Contract §Which command lines]
- [x] CHK018 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is the change for `--preflight yes` against ruling 372 named with its reason? [Conflict, Spec §Clarifications]
- [x] CHK019 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Is it required that the tests' own safety stop can't make the test green? [Measurability, Spec §FR-015]
- [x] CHK020 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is a control required that shows that the counters count? [Completeness, Spec §FR-017]

## Pause

- [x] CHK021 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is the reserved amount given for a higher, a lower and an unknown price? [Completeness, Spec §FR-012, §FR-013]
- [x] CHK022 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is it said that the pause stays open after a refusal? [Clarity, Spec §FR-013]

## Without a lock

- [x] CHK026 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Is it said for every kind of command line whether it needs the money lock? [Completeness, Spec §FR-021]
- [x] CHK027 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Are the start of a run, a later request and the correction of the records each covered? [Coverage, Spec §FR-021, §FR-022]
- [x] CHK028 (`closeout/converge-5268.md` at c50f725a52) Are "busy" and "can't be made" told apart, each with a true text? [Clarity, Spec §FR-023, Contract §Error codes]

## Limits of this work

- [x] CHK023 (`closeout/judge-5239-spec.md` at 67a2e13183; the text is unchanged since) Is it unmistakable that passing the tests doesn't lift the ban, and who lifts it? [Clarity, Spec §FR-019]
- [x] CHK024 (`closeout/converge-5239-2.md` at 0699d74deb; the text is unchanged since) Are the planted faults tied to requirements, and is it said that they wait for the owner's yes? [Traceability, Spec §FR-020]
- [x] CHK025 (`closeout/converge-5268.md` at c50f725a52) Are all new words for the person listed for the owner? [Completeness, Contract §New and changed words]
