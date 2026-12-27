# Dialect of a planned run: requirements checklist (MG-4210)

**Purpose**: review whether the requirements about the plan, the refusal, old plans and the note are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means that a reader who did not write the specification found the requirement good enough. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it said for every command that reads a plan (plan, run, rerun, detached start, studio) which dialect it uses? [Completeness, Spec §FR-002, §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK002 Are all places named in which the dialect has an effect? [Completeness, Spec §FR-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK003 Is it said what a person can do after each of the two refusals? [Completeness, Spec §FR-003, §FR-005, Contract §Refusal] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Clarity

- [x] CHK004 Is it clear when the dialect is written into the plan and when it is not? [Clarity, Spec §FR-001, §FR-004, §FR-008] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK005 Are the words of the note and of both messages fixed? [Clarity, Contract §Refusal, §Held cut] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK006 Are "dialect", "cell list", "brief pool", "cut" and "held" explained for a new reader? [Clarity, Spec §Input] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Consistency

- [x] CHK007 Do User Story 3 and FR-004 say the same about a plan without a dialect? [Consistency] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK008 Does the refusal at `factory plan` for an older plan (FR-005) agree with "an old plan runs as today"? [Consistency, Data model §Which dialect] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK009 Do the ledger's AC-1, AC-2 and AC-3 each have a requirement and a measurable outcome? [Traceability] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Scenario and Edge Case Coverage

- [x] CHK010 Is it said what happens in a folder made by `factory interleave`? [Coverage, Spec §Edge Cases, §Out of Scope] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK011 Is it said which reason is shown when digits stand on both sides of the cut and no dialect is known? [Edge Case, Spec §Edge Cases, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK012 Are songs that were held before the change covered? [Coverage, Spec §Out of Scope] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Acceptance Criteria Quality

- [x] CHK013 Can each success criterion be measured with made-up songs and without a provider? [Measurability, Spec §SC-001 to §SC-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK014 Does the planted fault correspond to what happens today? [Measurability, Spec §SC-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Public page

- [x] CHK015 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
