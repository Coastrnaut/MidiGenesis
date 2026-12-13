# Checklist: what is heard (MG-1518)

**Purpose**: are the rules for the notes complete and clear? | **Created**: 2026-12-13

- [x] CHK001 Is each of the five shapes defined by the voices that move? [Clarity, Spec FR-001]
- [x] CHK002 Is it said which parts follow the voicing and which do not? [Completeness, Spec FR-001]
- [x] CHK003 Is a doubled chord tone covered? [Edge Case, Clarifications]
- [x] CHK004 Is a range that is too narrow covered? [Edge Case, Spec FR-003]
- [x] CHK005 Is it said that plans without the word keep their hash? [Consistency, Spec FR-004]
- [x] CHK006 Is the moment of the "no effect" warning exact? [Clarity, Spec FR-005]
- [x] CHK007 Is the order with CADENCE and locked notes stated? [Conflict, Spec FR-006]

## Review 2026-12-13

All seven are met. CHK003 and CHK004 were open after the first draft and are answered in the clarifications.

## Second review 2026-12-13

All items were unticked and read again, against src/mgl/directives.cpp and src/mgl/compiler.cpp as well. All seven are met: the five shapes, the
roles, the doubles, the range, the hash, the moment of the warning and the order are all in the spec, and the code does the same.

- [x] CHK008 Is it said what happens to saved plans that already have the word? [Completeness, Spec Assumptions]

## Review of the additions (reader, 2026-12-13)

- [x] CHK009 Is the exact text of the announcement given, and who gets it when? [Clarity, Spec FR-007 to FR-009]
- [x] CHK010 Is it said how an older song is told from a new one, and that plans without a heard voicing stay byte for byte the same? [Completeness, Spec Clarifications, FR-007]
- [x] CHK011 Is it said which texts change now and which wait for a new version, and who makes it? [Consistency, Spec FR-010, contracts/ai-texts.md]
