# Paid Answers Checklist: A paid answer is judged by the song's own tuning

**Purpose**: Review the requirements about judging, naming and keeping paid answers before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[X]` means the requirement text was reviewed and is good enough to build from. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are all routes that judge an answer listed? [Completeness, Spec §FR-004] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-004 names actions, revisions, variants, full-song parts and the later checks; research R3 lists the callers
- [x] CHK002 Is it specified which part of a refused answer is stored and which is not? [Completeness, Spec §FR-007, §FR-014] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-007 and FR-014; fixed on review: a track name invented by the answer was not covered and is now excluded
- [x] CHK003 Is the behaviour specified when the store refuses the record? [Completeness, Spec §FR-010] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-010 and US3/4
- [x] CHK004 Are the parts of a reason in words listed? [Completeness, Spec §FR-006] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-006: track, bar and beat where known, what is wrong; US2/1 gives the values

## Requirement Clarity

- [x] CHK005 Is "never stricter" defined so that each pitch can be decided? [Clarity, Spec §FR-002] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-002: inside either range is accepted; SC-004 checks each pitch
- [x] CHK006 Is the moment of storing fixed relative to showing and to the next request? [Clarity, Spec §FR-007] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-007 names both moments
- [x] CHK007 Is it clear which refused answers count as paid, and what happens to offline ones? [Clarity, Spec Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - Edge Cases: an offline proposal is named but not listed, with the reason
- [x] CHK008 Are the numbers of shown and stored reasons, rows and notes given? [Clarity, Spec Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - 3 reasons shown, 20 stored, 20 rows; fixed on review: 64 notes per row was only in the plan

## Requirement Consistency

- [x] CHK009 Do FR-001 and FR-013 fit together, a new range for answers and no other notes when building? [Consistency] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-001 is about answers, FR-013 about the lookups that building uses; research R1 separates the callers
- [x] CHK010 Does FR-007 agree with the rule that Approvals holds only what can be approved? [Consistency, Spec Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - the second clarification says so, and Assumptions repeat it
- [x] CHK011 Does FR-010 agree with going on after a refusal (US3/2)? [Consistency] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - the fourth clarification: only an answer that cannot be stored stops the rest

## Acceptance Criteria Quality

- [x] CHK012 Can SC-001 fail today, and does SC-002 say which fault must be found? [Measurability] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - SC-001 names 0 of 4 before; SC-002 names the old lookup
- [x] CHK013 Do SC-003 and SC-004 cover all programs and pitches instead of examples? [Measurability] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - SC-003 and SC-004 speak of all pitches and all catalogued programs

## Scenario and Edge Case Coverage

- [x] CHK014 Are drums, unknown programs and picked bass covered? [Coverage, Spec Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - first and second edge case
- [x] CHK015 Is an answer that cannot be read covered, with what the person sees? [Coverage, Spec Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - edge case "notes cannot be read": the reason is kept, and it is said that none could be read
- [x] CHK016 Is reopening the song covered, including that nothing is sent? [Coverage, Spec §US3/3, §FR-009] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - US3/3 and FR-009; SC-005 counts requests after reopening
- [x] CHK017 Are older songs without the record covered? [Coverage, Spec §US3/5] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - US3/5 and Assumptions: no migration

## Privacy

- [x] CHK018 Is it stated that the model's words, keys and addresses are not stored? [Privacy, Spec §FR-014] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - FR-014 and US3/6
- [x] CHK019 Is it stated whether the record leaves with a backup or an archive? [Privacy, Spec Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - Assumptions: they go into backup and archive, like candidates; checked: the archive leaves out only transcripts (archive.cpp:384)

## Dependencies and Assumptions

- [x] CHK020 Is it said which routes a person can reach today and how the others are proved? [Assumption, Spec Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - first assumption
- [x] CHK021 Are the things left out named (range in the request, applying a refused answer)? [Scope, Spec Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
  - third and fourth assumption
- [x] CHK022 Is the record's field list in the plan consistent with the spec's entity? [Consistency, data-model.md] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [ ] CHK023 Which public page names this behaviour, and does it change with this feature? (open; the reader's answer: docs/guides/ai-composer.md:152-155 and :414 describe it, no change)
  - fixed on review: the entity did not name the served model and the MOCK mark

## Notes

Reviewed item by item on 2026-12-22: 22 of 22 met after four changes to spec.md (CHK002, CHK008, CHK022 and the wording of FR-014).
