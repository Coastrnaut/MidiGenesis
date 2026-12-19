# Apply Checklist: Apply exactly what was previewed

**Purpose**: Requirements quality for behaviour, refusals, nothing-stored rules and test naming
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (reviewed by the slot agent under the owner's
standing rule that every item is evaluated before analyze); it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the comparison of applied and previewed notes defined field by field (start, length, pitch, velocity)? [Completeness, Spec §FR-002]
- [x] CHK002 - Are refusal codes named for every failure (differs, stale, no preview, other branch)? [Completeness, Spec §FR-002, §FR-003, §FR-005, §FR-008]
- [x] CHK003 - Is the state of the preview after a refused apply specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 - Is 'strategy candidate' defined in terms of the studio's preview? [Clarity, Spec §Input]
- [x] CHK005 - Is 'dismiss leaves the song unchanged' stated as no version, decision, event or checkpoint and byte-identical content? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK006 - Do the edge cases (locked notes, empty preview, other target track) agree with FR-002's one-for-one rule? [Consistency, Spec §Edge Cases]
- [x] CHK007 - Is the studio panel bound to the same rule as the tested one? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK008 - Is the ledger test name carried into the spec and measurable outcomes stated as counts? [Measurability, Spec §Input, §SC-001..003]

## Scenario Coverage

- [x] CHK009 - Are stale-song and cross-branch scenarios covered, not only the primary apply? [Coverage, Spec §US1-3, §FR-008]
- [x] CHK010 - Is the regeneration failure mode of the AC (apply re-runs the strategy) excluded by a requirement? [Coverage, Spec §FR-001]

## Notes

- Reviewed against spec.md, plan.md and contracts/ on 2026-12-18; gaps found (refusal codes, refused-apply state,
  cross-branch apply, chords at clip ends, version reasons, other-branch accept) were written into the specs before ticking.
