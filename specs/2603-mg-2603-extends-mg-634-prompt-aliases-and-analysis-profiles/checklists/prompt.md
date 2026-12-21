# Prompt Fields Requirements Checklist (MG-2603)

**Purpose**: Unit tests for the requirements of the prompt-fields part
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Completeness

- [ ] CHK001 - Are all tempo words listed with their kind and band value? [Completeness, Spec §Clarifications, §US1]
- [ ] CHK002 - Is every field (key, tempo, metre, length, preset) given a stated and a default line? [Completeness, Spec §US2]
- [ ] CHK003 - Is the split into two parts stated with the residual named? [Completeness, Spec §Scope split]

## Clarity

- [ ] CHK004 - Is the line order fixed? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is "joined accidental" defined? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is "whole word" defined for tempo words? [Clarity, Spec §Edge Cases]

## Consistency

- [ ] CHK007 - Is FR-005 (only generate --prompt) consistent with SC-004? [Consistency]
- [ ] CHK008 - Do flag overrides (--tempo, --meter, --duration, --bars) keep winning? [Consistency, Spec §US1-AS6]

## Coverage

- [ ] CHK009 - Are negative key spellings covered? [Coverage, Spec §US3-AS2]
- [ ] CHK010 - Are a stated tempo plus a word, and several words, covered? [Coverage, Spec §US1-AS4, AS5]
- [ ] CHK011 - Is the unknown-genre notice covered? [Coverage, Spec §US2-AS4]

## Non-Functional and Honesty

- [ ] CHK012 - Is "never silent" kept for every field? [Honesty, Spec §FR-003]
- [ ] CHK013 - Are offline, Qt-free and no-golden-change stated? [Non-Functional, Spec §SC-004, Plan]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
