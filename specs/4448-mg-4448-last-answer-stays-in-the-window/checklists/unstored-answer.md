# Unstored Answer Checklist: An answer of an AI action that can't be stored stays in the window

**Purpose**: Check whether the requirements say completely and clearly what happens to a paid answer that the song can't take
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The writer ticks nothing.

## Requirement Completeness and Clarity

- [x] CHK001 Is "unstored answer" defined, with where it lives and how long? [Clarity, Spec §Key Entities, §FR-001]
- [x] CHK002 Are the facts the window has to name (arrived, not stored, why, nothing sent again) listed in full? [Completeness, Spec §FR-002]
- [x] CHK003 Is it specified on which version of the song and with which checks a late answer is stored? [Clarity, Spec §FR-003]
- [x] CHK004 Is it clear which buttons are off meanwhile, and that the person is told why? [Clarity, Spec §US1 scenario 5, §FR-004]
- [x] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008]

## Consistency

- [x] CHK006 Do the requirements agree with MG-4400 on what is listed when earlier answers were stored? [Consistency, Spec §US1 scenario 4]
- [x] CHK007 Is the question the same in kind, default and buttons as the one of MG-4399? [Consistency, Spec §FR-005]
- [x] CHK008 Do "no other file" and "the answer isn't lost" fit together, with the remaining loss named? [Consistency, Spec §FR-007, §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK009 Are the first, a later and several unstored answers covered? [Coverage, Spec §US1, §Edge Cases]
- [x] CHK010 Is a refused answer covered on every way a usable one is? [Coverage, Spec §FR-001, §FR-003]
- [x] CHK011 Is it said what holds when the song was edited, or the earlier answers were decided, before the late one is stored? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Does the spec say what happens when another song is opened meanwhile? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK013 Can the number of requests in each success criterion be counted? [Measurability, Spec §SC-001, §SC-002, §SC-004]
