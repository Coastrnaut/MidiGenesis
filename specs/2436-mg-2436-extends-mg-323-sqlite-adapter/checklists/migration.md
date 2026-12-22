# Migration Requirements Checklist: MG-2436

**Purpose**: Requirements quality for Unicode fidelity across the schema upgrade
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are the exact test titles, including the decomposed accent and the 4-byte character, written down? [Completeness, Spec §Clarifications]
- [ ] CHK002 - Is the migration path (schema reached by the downgrade, the upgrade on open, the second reopen) stated step by step? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is Unicode in song content (track names) covered as well as the workspace title? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "byte-identical" defined, including that no normalization is applied? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the maximum-length case tied to a named limit? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK006 - Do SC-001's counts match the number of titles in the clarifications? [Consistency]
- [ ] CHK007 - Is the pass signal of the test described the same way in the plan and contract as the registration helper provides it? [Consistency, Plan §Summary]

## Acceptance Criteria Quality

- [ ] CHK008 - Does the planted lossy copy name the comparison that must reject it? [Measurability, Spec §FR-003]

## Scope & Dependencies

- [ ] CHK009 - Is the case where the test finds a real loss scoped (where the fix goes, what must still hold)? [Spec §FR-004]
- [ ] CHK010 - Is the owner-start label of the ledger entry recorded as a dependency for implementation? [Assumption, Gap]
