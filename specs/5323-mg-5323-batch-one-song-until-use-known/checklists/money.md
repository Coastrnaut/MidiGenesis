# Money Checklist: A song batch makes one song at a time until it knows what one song uses

**Purpose**: judge whether the requirements settle every case in which several songs could start without a known use, or a song without a figure
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: Custom checklist, owned by the reviewer. `[x]` means that the reviewer found the requirement well written; it doesn't mean that the code does it. The writer
ticks nothing here (tick rule of 2026-12-26: only from an independent reader's written report).

## Requirement Completeness

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it defined which songs make the use of one song known, by state (came in full, held, failed, refused, cut off, timed out, uncertain, still going)? [Completeness, Spec §FR-002]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it said what happens after a first song that ends without a figure, for each cause (no whole second, no rise, a reset, failed, uncertain end)? [Completeness, Spec §Clarifications, §Edge Cases]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the result defined for every way in which a full reading can be missing (an error, nothing, a refused reader, an old one)? [Completeness, Spec §FR-004]
- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the requirements for a song that is booked already and finds others under way written down? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is "full reading" defined so that a reader can tell a shared reading, a reply's event, an own report and typed figures apart? [Clarity, Spec §Clarifications]
- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is "being made" / "under way" clear about the time between the reply and the finished record and usage reading? [Clarity, Spec §FR-001]
- [x] CHK007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is "once per wait" clear when the next waiting song follows the one before? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Do FR-004 (no full reading: pause) and FR-005 (a full reading without a five-hour figure: as today) exclude each other in every case? [Consistency, Spec §FR-004, §FR-005]
- [x] CHK009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Does the figure of a failed song count the same way in the clarifications, FR-002 and the edge case of the time limit? [Consistency, Spec §FR-002]
- [x] CHK010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the replaced sentence of MG-4573 named, and does the rest of that feature stay without a conflict? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Can each success criterion be counted (songs started, places where the line is seen)? [Measurability, Spec §SC-001 to §SC-005]
- [x] CHK012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Does every requirement have a test that is red without the feature, or a named plant where it is green at once? [Traceability, Spec §Tests]

## Scenario Coverage

- [x] CHK013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are a batch that is started again, two batches on one login, and a killed runner covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is a login that reports no five-hour figure covered for both times: never, and later in the batch? [Coverage, Spec §US1, §Edge Cases]
- [x] CHK015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are extra usage, the session limit and "wait for the reset" covered together with the rule? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK016 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it settled that the most songs at once named by the person doesn't switch the rule off? [Coverage, Spec §FR-007]

## Dependencies & Assumptions

- [x] CHK017 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the limits said openly: up to two songs with two batches on one login, the estimate is no upper limit, other programs' use? [Assumption, Spec §Assumptions]
- [x] CHK018 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the cost of the rule (time while one song is made) stated and bounded? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads the state of these boxes and doesn't change them.
