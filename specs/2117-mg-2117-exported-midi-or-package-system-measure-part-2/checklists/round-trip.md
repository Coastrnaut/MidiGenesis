# Round Trip Requirements Checklist: What a MusicXML score lost

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are all kinds of loss listed? [Completeness, Spec §FR-001]
- [X] CHK002 Is "lost" told apart from "changed"? [Clarity, Spec §Clarifications]
- [X] CHK003 Can the result be measured? [Measurability, Spec §FR-002]

## Second pass against the program (2026-12-13)

- [X] CHK004 Is it said which losses have a bar and which are counted per part? [Clarity, Spec §FR-001]
- [X] CHK005 Is the note F1 defined by a formula? [Clarity, Spec §FR-002]
- [X] CHK006 Is it defined how a long list is shown? [Gap, Spec §Edge Cases]
- [X] CHK007 Are the things that are not compared named? [Completeness, Spec §Edge Cases]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK004 to CHK007 were not met; the spec and the contract now answer them.
