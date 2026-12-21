# Requirements Quality Checklist: pad and bass guard

**Purpose**: Unit tests for the MG-1544 requirements | **Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

Ownership: `[x]` = requirement text judged adequate by the feature author (autonomous run, 2026-12-12).

- [x] CHK001 - Are both degeneracy conditions defined measurably? [Spec §Clarifications, FR-001]
- [x] CHK002 - Is "pedal request" defined? [Spec §Clarifications]
- [x] CHK003 - Is the repair rule complete (splitting, alternation, fallback)? [Spec §Clarifications, Contract]
- [x] CHK004 - Is the default and byte identity of existing songs stated? [Spec §FR-004]
- [x] CHK005 - Is the AC-2 failure (one held pitch for a section) a scenario? [Spec §US1/AC1]
- [x] CHK006 - Are non-degenerate lines required to stay unchanged? [Spec §US1/AC3, SC-002]
- [x] CHK007 - Is AC-1's lane and test name recorded? [Spec §Input, Assumptions]
- [x] CHK008 - Are edge cases (empty, single note, no chord) covered? [Spec §Edge Cases]
- [x] CHK009 - Is "written, not run" recorded? [Spec §Assumptions]

## Every route (amendment 004, reviewed 2026-12-21 against the amendment text)

- [x] CHK010 - Is every route of AC-2 listed with its switch and the place where repairs are named? [Amendment 004 table]
- [x] CHK011 - Is the default stated, with the reason why it stays off and who may change it? [Amendment 004 Decisions]
- [x] CHK012 - Is it defined which value wins when a step asks for one and the song stores another? [Amendment 004 Decisions]
- [x] CHK013 - Are the exceptions to "never" listed (engines that hold, intended one-note parts, repairs that are not possible)? [R-002]
- [x] CHK014 - Is the treatment of locked notes and of notes outside the changed bars defined? [Amendment 004 Decisions]
- [x] CHK015 - Are the entry points without a switch of their own named instead of left out? [Amendment 004 "What stays open"]
- [x] CHK016 - Can R-001 to R-005 each be measured (a finding count, equal bytes, a refusal, an identical replay)? [Amendment 004 Tests]

## Notes
- All met as written.
