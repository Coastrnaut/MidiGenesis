# Promotion Requirements Quality Checklist: Draft promotion flags harmonic interference

**Purpose**: Unit tests for the requirements of MG-1240 (promotion correctness, false-positive control, test evidence)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the three versions the check compares (base, main, draft) named, with where the base comes from? [Completeness, Spec FR-001, Clarifications]
- [x] CHK002 Is the content of a finding fully listed (track, bars, chords on both sides, kind, key)? [Completeness, Spec FR-004, FR-005]
- [x] CHK003 Is the behaviour when the base version cannot be read specified? [Gap, Exception Flow]

## Requirement Clarity

- [x] CHK004 Is "chord change in a bar" defined precisely (which chords count for a bar)? [Clarity, Spec FR-002, Assumptions]
- [x] CHK005 Is "draft-written note" defined, including removed notes? [Clarity, Spec FR-003, Edge Cases]
- [x] CHK006 Is "for review" made concrete (advisory, no refusal)? [Clarity, Spec FR-006, Clarifications]

## Requirement Consistency

- [x] CHK007 Do the spec, data model and contract agree on 1-based bars and track-id ordering? [Consistency, Spec FR-004, FR-005]
- [x] CHK008 Is the "draft changed chords the same way" case consistent between FR-002 and US2 scenario 3? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Does each ledger AC map to a named test case, with a planted failure for AC-1? [Measurability, Spec US1, US2]
- [x] CHK010 Are false-positive criteria quantified (0 findings in named cases)? [Measurability, Spec SC-002]

## Scenario and Edge Case Coverage

- [x] CHK011 Are percussion, multi-bar notes, removed/added chords on main covered? [Coverage, Spec Edge Cases]

## Non-Functional and Dependencies

- [x] CHK012 Is it stated that staging stays read-only and contacts no provider? [Non-Functional, Spec FR-006, FR-007]
- [x] CHK013 Is the dependency on MG-384 merge-base discovery documented? [Dependency, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Review 2026-12-12 (feature agent, before analyze): 12 items met as written. CHK003 was a gap: fixed by adding
  the base-read failure edge case to spec.md (same error family as MG-384 staging, matching the contract); then ticked.
