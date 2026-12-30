# Money Checklist: A song batch makes one song at a time until it knows what one song uses

**Purpose**: judge whether the requirements settle every case in which several songs could start without a known use, or a song without a figure
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: Custom checklist, owned by the reviewer. `[x]` means that the reviewer found the requirement well written; it doesn't mean that the code does it. The writer
ticks nothing here (tick rule of 2026-12-26: only from an independent reader's written report).

## Requirement Completeness

- [ ] CHK001 Is it defined which songs make the use of one song known, by state (came in full, held, failed, refused, cut off, timed out, uncertain, still going)? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it said what happens after a first song that ends without a figure, for each cause (no whole second, no rise, a reset, failed, uncertain end)? [Completeness, Spec §Clarifications, §Edge Cases]
- [ ] CHK003 Is the result defined for every way in which a full reading can be missing (an error, nothing, a refused reader, an old one)? [Completeness, Spec §FR-004]
- [ ] CHK004 Are the requirements for a song that is booked already and finds others under way written down? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is "full reading" defined so that a reader can tell a shared reading, a reply's event, an own report and typed figures apart? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "being made" / "under way" clear about the time between the reply and the finished record and usage reading? [Clarity, Spec §FR-001]
- [ ] CHK007 Is "once per wait" clear when the next waiting song follows the one before? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 Do FR-004 (no full reading: pause) and FR-005 (a full reading without a five-hour figure: as today) exclude each other in every case? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK009 Does the figure of a failed song count the same way in the clarifications, FR-002 and the edge case of the time limit? [Consistency, Spec §FR-002]
- [ ] CHK010 Is the replaced sentence of MG-4573 named, and does the rest of that feature stay without a conflict? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Can each success criterion be counted (songs started, places where the line is seen)? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK012 Does every requirement have a test that is red without the feature, or a named plant where it is green at once? [Traceability, Spec §Tests]

## Scenario Coverage

- [ ] CHK013 Are a batch that is started again, two batches on one login, and a killed runner covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is a login that reports no five-hour figure covered for both times: never, and later in the batch? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK015 Are extra usage, the session limit and "wait for the reset" covered together with the rule? [Coverage, Spec §US2, §Edge Cases]
- [ ] CHK016 Is it settled that the most songs at once named by the person doesn't switch the rule off? [Coverage, Spec §FR-007]

## Dependencies & Assumptions

- [ ] CHK017 Are the limits said openly: up to two songs with two batches on one login, the estimate is no upper limit, other programs' use? [Assumption, Spec §Assumptions]
- [ ] CHK018 Is the cost of the rule (time while one song is made) stated and bounded? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads the state of these boxes and doesn't change them.
