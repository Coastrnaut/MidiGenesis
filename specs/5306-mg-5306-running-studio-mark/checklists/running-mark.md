# Running Mark Checklist: A running studio stays marked as running for as long as it runs

**Purpose**: Judge whether the requirements keep booked money booked while a studio runs, and keep an opening from writing
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

`[x]` means an outside reader judged the requirement's writing good enough; it says nothing about the code. The writer leaves
every box open (tick rule, owner 2026-12-26).

## Requirement Completeness

- [ ] CHK001 Does the spec say for how long a mark must stay valid, and that it doesn't depend on the thread that made the send? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it stated what a studio does when its mark can't be taken, its holding thread can't start or its run file can't be written? [Completeness, Spec §Edge Cases]
- [ ] CHK003 Is it stated which files a marking studio removes and which it must leave? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "a run file's name" defined precisely enough that every other name is clearly a stray file? [Clarity, Spec §FR-002]
- [ ] CHK005 Is "something to give back" defined so that it is clear when the folder may be read? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 Does FR-004 (a marking studio removes files) agree with FR-005 and MG-4716 SC-001 (an opening writes nothing)? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK007 Does passing over stray files (FR-002) agree with ruling 495's rule that in every doubt the amount stays booked? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 Can SC-001 be measured on the platform where the fault shows, and is it said that it passes elsewhere before and after? [Measurability, Spec §SC-001, §Assumptions]
- [ ] CHK009 Is it stated how SC-003 is checked, given that no test can see it? [Measurability, Spec §SC-003]

## Scenario Coverage

- [ ] CHK010 Is there a scenario for the amount being given back once the running studio has ended? [Coverage, Spec §US1]
- [ ] CHK011 Is a studio that is writing its own run file at the moment of another's reading covered? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [ ] CHK012 Are a folder that can't be read, a lock that can't be created and a removal that fails each covered? [Edge Case, Spec §Clarifications, §Edge Cases]
- [ ] CHK013 Is it stated that process numbers are never used, so a number used again can't make a studio look alive? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK014 Is the dependency of MG-5284 (ruling 508) on this mark stated, and the base this feature sits on named? [Dependency, Spec §Assumptions]
- [ ] CHK015 Is it stated that tests come first, each red on the code before its fix, with no planted fault in a finished tip? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is it marked that the four faults were found by reading and not seen in a run? [Assumption, Spec §Background]

## Notes

- `/speckit-implement` reads these boxes but does not change them.
