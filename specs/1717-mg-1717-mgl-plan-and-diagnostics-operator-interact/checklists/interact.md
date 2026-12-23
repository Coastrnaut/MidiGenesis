# Operator Interaction Requirements Checklist: MG-1717

**Purpose**: Requirements-quality review of the lex exit code, genre notice and section-local parameter
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied.

## Completeness

- [x] CHK001 Is the set of commands covered by "every MGL command" listed or defined by a rule? [Completeness, Assumptions, SC-001]
- [x] CHK002 Is "lex failure" defined so it can be told apart from other parse errors? [Clarity, Clarifications]
- [x] CHK003 Is the output on refusal (diagnostic format, stream) specified? [Completeness, contracts/cli.md]
- [x] CHK004 Is the multi-seed fuzz case specified? [Edge Case, Clarifications]

## Clarity

- [x] CHK005 Is "the offline brief parser" identified, and the composer brief's refusal placed? [Clarity, Assumptions]
- [x] CHK006 Are both AC-2 outcomes (genre used; named fallback) stated with examples? [Clarity, Spec §US2]
- [x] CHK007 Is "outside the section" defined (by note start tick per section)? [Clarity, data-model.md]

## Consistency and Coverage

- [x] CHK008 Is the "no change for plans that lex" rule consistent with the three call sites? [Consistency, Spec §FR-005, plan.md]
- [x] CHK009 Is a planted fault defined for AC-3 (a whole-track parameter)? [Coverage, research.md R3]
- [x] CHK010 Is the limit of AC-2 for words the parser cannot know as genres recorded? [Assumption, research.md R2]
- [x] CHK011 Is the no-new-diagnostic-code rule stated? [Consistency, Spec §FR-005]

## Notes

- `/speckit-implement` reads these markers and does not change them.
