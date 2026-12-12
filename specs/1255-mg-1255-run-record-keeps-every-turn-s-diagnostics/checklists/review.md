# Requirements Review Checklist: Run record keeps every turn's diagnostics

**Purpose**: Requirements-quality review (record completeness, clarity, consistency, compatibility, privacy)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 Are all fields of a turn entry specified? [Completeness, Spec §FR-001]
- [ ] CHK002 Are both writers (report, per-cell run file) and the reader named? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the behaviour for reports written before the feature specified? [Completeness, Spec §US2]

## Requirement Clarity

- [ ] CHK004 Is "turn" defined so tool-loop calls are not counted as turns? [Clarity, Spec §Edge Cases]
- [ ] CHK005 Is the diagnostic representation (formatted line vs structured object) stated once and used the same way in spec, plan, data model and contract? [Clarity, Consistency]
- [ ] CHK006 Is the per-turn bound quantified (100) and the total count required? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK007 Is FR-004 (repair message unchanged) consistent with the 100-diagnostic bound (repair message keeps its own list)? [Consistency]
- [ ] CHK008 Is "errors only" (Clarifications) reflected in FR-001? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Are SC-001..SC-003 checkable with counts or byte equality? [Measurability]
- [ ] CHK010 Does US1 include a planted failing case for today's final-turn-only record? [Acceptance]

## Edge Cases, Privacy and Offline

- [ ] CHK011 Are the no-plan-text, provider-failure and many-diagnostics cases defined? [Edge Case]
- [ ] CHK012 Is redaction specified (no prompt, plan text or answer in turns)? [Privacy]
- [ ] CHK013 Is byte identity of offline-arm records required? [Spec §FR-003, §SC-003]
- [ ] CHK014 Is the offline, mock-only test rule stated? [Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
