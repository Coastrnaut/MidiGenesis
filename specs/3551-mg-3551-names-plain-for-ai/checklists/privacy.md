# Privacy checklist: requirements quality

**Purpose**: Check that the cleaning of names is stated so that it can be judged
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are all places named where a name enters the text for the AI? [Completeness, Spec FR-001]
- [X] CHK002 Is the longest name a number? [Clarity, Spec FR-001]
- [X] CHK003 Is the order of replacing secrets and cutting stated? [Clarity, Spec FR-003]
- [X] CHK004 Is stated that notes and the song's own names stay? [Completeness, Spec FR-004]
- [X] CHK005 Is the case of an empty result covered? [Edge Case, Spec Edge Cases]
- [X] CHK006 Is the person's choice to withhold names kept? [Consistency, Spec FR-005]
- [X] CHK007 Can "plain names change nothing" be measured? [Measurability, Spec SC-002]

## Review 2026-12-13

Each item was read against spec.md and plan.md.

- CHK001: Met: overview, chosen part, critic's summary; the tools' JSON is excluded with a reason. CHK002: Met: 200 bytes. CHK003: Met
- CHK004: Met. CHK005: Met: role and number. CHK006: Met. CHK007: Met: letter for letter
