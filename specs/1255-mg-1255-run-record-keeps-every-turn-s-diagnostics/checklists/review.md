# Requirements Review Checklist: Run record keeps every turn's diagnostics

**Purpose**: Requirements-quality review (record completeness, clarity, consistency, compatibility, privacy)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Are all fields of a turn entry specified? [Completeness, Spec §FR-001]
- [x] CHK002 Are both writers (report, per-cell run file) and the reader named? [Completeness, Spec §FR-002]
- [x] CHK003 Is the behaviour for reports written before the feature specified? [Completeness, Spec §US2]

## Requirement Clarity

- [x] CHK004 Is "turn" defined so tool-loop calls are not counted as turns? [Clarity, Spec §Edge Cases]
- [x] CHK005 Is the diagnostic representation (formatted line vs structured object) stated once and used the same way in spec, plan, data model and contract? [Clarity, Consistency]
- [x] CHK006 Is the per-turn bound quantified (100) and the total count required? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK007 Is FR-004 (repair message unchanged) consistent with the 100-diagnostic bound (repair message keeps its own list)? [Consistency]
- [x] CHK008 Is "errors only" (Clarifications) reflected in FR-001? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-003 checkable with counts or byte equality? [Measurability]
- [x] CHK010 Does US1 include a planted failing case for today's final-turn-only record? [Acceptance]

## Edge Cases, Privacy and Offline

- [x] CHK011 Are the no-plan-text, provider-failure and many-diagnostics cases defined? [Edge Case]
- [x] CHK012 Is redaction specified (no prompt, plan text or answer in turns)? [Privacy]
- [x] CHK013 Is byte identity of offline-arm records required? [Spec §FR-003, §SC-003]
- [x] CHK014 Is the offline, mock-only test rule stated? [Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
- Review 2026-12-12 (lead agent): 14/14 met after one fix. CHK005: research.md, data-model.md and contracts/cell-turns.md
  said structured objects while FR-001 says formatted lines; all now use formatted error lines, as FR-001 states.
