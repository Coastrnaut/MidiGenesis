# Engine Rule and Acceptance Checklist: Plan-to-MGL realisation keeps the declared mode

**Purpose**: Requirements-quality review of the swell third rule, byte-identity, determinism, acceptance thresholds,
golden handling and estimator scope (reviewer, before implement)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the third choice defined for every context: chord with major third, chord with only minor third, no chord, chord without a third, and neither available? [Completeness, Spec §FR-001, Contract table]
- [x] CHK002 Is the octave placement of the third (12 + interval above the swell root) stated? [Completeness, Spec §FR-001]
- [x] CHK003 Are the parts of the engine that must not change (drone, sparkles, density cap, register clipping, note order) named? [Completeness, Contract]
- [x] CHK004 Is the handling of changed committed goldens (regenerate, list old and new values with the reason) required? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "keeps the declared mode" made measurable (F# share below 0.01 of duration-weighted histogram, notes-only key D minor)? [Clarity, Spec §FR-005, SC-001]
- [x] CHK006 Are the exact JSON fields of the acceptance named (`declared`, `stored`, `notes_only.key`, `pc_histogram[6]`)? [Clarity, Spec §FR-005]
- [x] CHK007 Is the prompt input of the acceptance pinned to a source (P001 text and hints from tuning.json, seed 2026)? [Clarity, Spec §FR-005]
- [x] CHK008 Is "byte-identical for major" bounded to the cases it covers (major chord, or no chord with a scale major third above the root)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK009 Do the Clarifications (fix at the engine) and FR-004 (conversion and arm logic unchanged) agree? [Consistency, Spec §Clarifications, FR-004]
- [x] CHK010 Is the major-first preference the same in the chord rule and the scale rule, and does it match the split-third edge case? [Consistency, Spec §FR-001, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 Does every user-story scenario map to a named test (CLI test for US1, `ambienceKeepsMode` for US2)? [Measurability, Spec §FR-005, FR-006]
- [x] CHK012 Is determinism stated as a checkable property (two runs byte-identical; RNG draws in the same order)? [Measurability, Spec §FR-003, US1 scenario 3]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the case where the plan asks for the raised third (a major chord in a minor key) covered so the fix does not remove wanted raised thirds? [Coverage, Spec §US2 scenario 3]
- [x] CHK014 Are unknown scale names and chord changes inside a swell's four bars addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is A1's refinement covered by the same acceptance as A2? [Coverage, Spec §US1 scenario 2, Edge Cases]

## Dependencies and Assumptions

- [x] CHK016 Is the estimator's possible D-major reading on third-poor material assigned to FB-029, with report-not-tune behaviour stated? [Assumption, Spec §Clarifications, Assumptions]
- [x] CHK017 Is the scope limit for other engines with fixed major intervals stated (only engines sounding in P001 A1/A2; others listed)? [Dependency, Spec §Clarifications]
- [x] CHK018 Are offline-only runs and no provider use stated? [Non-Functional, Spec §Assumptions, Plan Constitution Check]

## Notes

- Review pass 1 found CHK006 (field names) and CHK014 (unknown scale, chord change in a swell) unmet; spec FR-005,
  Edge Cases and the contract were fixed, then all 18 items were ticked.
- `/speckit-implement` reads these markers and does not change them.
