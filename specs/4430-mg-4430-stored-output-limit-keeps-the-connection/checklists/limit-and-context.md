# Limit and Context Requirements Checklist: A stored output limit keeps the local connection's values

**Purpose**: Are the requirements on the stored values, the note and the requests complete, clear and consistent?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: A box belongs to the reader who did not write the spec. `[x]` means that the requirement is well written, not that the code is done.

## Requirement Completeness

- [x] CHK001 Are all four values named that must stay when a limit is stored? [Completeness, Spec §FR-001] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:111-112 and 129: context length, timeout and the two switches (tools, structured answers). The stored group has two more switches (src/qt/providersettings.cpp:180-181), covered only by the word "switches".
- [x] CHK002 Is it said for the storing, the reading and the request what happens while the numbers do not fit? [Completeness, Spec §FR-001, FR-002, FR-004] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Storing spec.md:111-112, reading 113, request 115-116.
- [x] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:124-125; docs/guides/ai-composer.md:1071-1077 (step 4) says that the local model's values stay as they are.
- [x] CHK004 Is every place listed in which the limit may still be lowered by the program? [Completeness, Spec §FR-007, Clarifications] -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): "Reset to automatic" of the provider parameters, which sets the 3 limits again, was missing from the clarification; added; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 312): repaired with its sentence (lead decision 8: MG-4472); open until a reader has seen the repair (reader tick01, 2026-12-24: right)

## Requirement Clarity

- [x] CHK005 Is "does not fit" defined, with the case of two equal numbers and the unknown context length? [Clarity, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:101-102 (0 = nothing to compare; equal = does not fit) and data-model.md:13.
- [x] CHK006 Is the difference between a damaged value and a value that does not fit unambiguous? [Clarity, Spec §FR-003, US1] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:54-55 and 114 against 111-113; data-model.md:13-14 says it outright (two correct values, not a damaged one).
- [x] CHK007 Is it stated what the note must contain and where it is shown? [Clarity, Spec §FR-005, Clarifications] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:117-118 and 31: both numbers and what to change, in the status line of the Models panel.

## Requirement Consistency

- [x] CHK008 Do the requirements agree with the contract of MG-4318, "everything not named in a row stays as it is stored"? [Consistency, Spec §FR-008] -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-008 called MG-4318's contract unchanged though its reset paragraph is the behaviour FR-001 ends; FR-008 now says that paragraph no longer holds (MG-4318's own contract was corrected the same day); open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 313): repaired with its sentence; open until a reader has seen the repair (reader tick01, 2026-12-24: right)
- [x] CHK009 Do the note and the refusal of a single request say the same about what is not sent? [Consistency, Spec §FR-004, FR-005] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-004 spec.md:115-116 and the note in contracts/limit-and-context.md:15-16 say the same (more than the context length is not sent).

## Scenario and Edge Case Coverage

- [x] CHK010 Are the saves covered that worked until now only because the values were thrown away? [Coverage, Spec §US3] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:79-97 and FR-006, FR-007.
- [x] CHK011 Are values that were lost earlier, and an older program on the same settings, covered? [Edge Case, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:104-105 and 147.
- [x] CHK012 Is it stated what the panel says when another reason stops requests at the same time? [Coverage, Spec §Clarifications] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:31-32: the other reason stays, it comes first.

## Acceptance Criteria Quality

- [x] CHK013 Can each success criterion be counted? [Measurability, Spec §SC-001 to SC-005] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:136-142: 1 setting, 0 requests, 1 of 1 and 0 of 3, tests green, six faults.
- [x] CHK014 Is each planted fault tied to one requirement? [Measurability, Spec §SC-005] -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): SC-005 tied the six faults to tests only; each now names its FR; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): SC-005 (:141-143) names six faults, each with one requirement: FR-001, 002, 004, 005, 006, 007, and each fits its text.

## Notes

- `/speckit-implement` reads the state of these boxes and does not change it.
