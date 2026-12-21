# Requirements Quality Checklist: MGL schema provider check (MG-3438)

**Purpose**: Validate the requirements for checking the shipped schema
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

- [ ] CHK001 - Is the asserted result (ok and problems) required, not only that the call runs? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the tally categories defined so every problem falls in one? [Clarity, data-model.md]
- [ ] CHK003 - Is the reason AC-2 is not met stated with the facts (keywords, optional count) and the decision owner? [Completeness, Clarifications]
- [ ] CHK004 - Is it stated that neither the checker nor the schema changes, consistently with SC-003? [Consistency, Spec §FR-004]
- [ ] CHK005 - Is the planted-keyword case defined on an otherwise accepted schema? [Coverage, Spec §FR-003]
- [ ] CHK006 - Is the missing or broken schema file case covered? [Exception Flow, US1-3]
- [ ] CHK007 - Is a proposed follow-up named for the owner or research? [Dependencies, research.md]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
