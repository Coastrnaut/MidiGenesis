# Requirements Quality Checklist: song flow launch and refusal (MG-2870)

**Purpose**: Unit tests for the requirements: prerequisites, refusal record, retained work, no-send rules
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement quality criterion met; it does not mean the code is done.

- [ ] CHK001 Are the four prerequisites, their order and their statuses defined? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the error-result list for consent and budget refusals defined with exit codes? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all refused-plan fields named? [Completeness, Spec §FR-003]
- [ ] CHK004 Is "exact attempted revision" defined? [Clarity, Clarifications]
- [ ] CHK005 Is "located error" defined, including when no reason names a place? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is the offline dry run's behaviour stated consistently in clarifications and edge cases? [Consistency]
- [ ] CHK007 Is storing the refusal with `--fallback offline` consistent between FR-004 and the clarifications? [Consistency]
- [ ] CHK008 Is the planted-result rejection measurable? [Measurability, Spec §SC-003]
- [ ] CHK009 Are no-resend and no-silent-fallback stated? [Privacy, Spec §FR-006]
- [ ] CHK010 Is "role work" scoped with its reason? [Assumption, Spec §Assumptions]
- [ ] CHK011 Is it stated that dry runs store nothing and make no branch? [Coverage, Spec §US1]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
