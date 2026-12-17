# Requirements Quality Checklist: twists (MG-3667)

**Purpose**: Review the requirement quality of the variant table, rule, slot, manifest record and refusals.
**Created**: 2026-12-17
**Ownership**: `[x]` means the reviewer judged the requirement text satisfactory, not that code is done.

## Requirement Completeness

- [x] CHK001 Are the variant id and text rules fully stated (characters, length, uniqueness, reserved "none")? [Completeness, Spec §FR-001]
- [x] CHK002 Are both assignment rules defined with every parameter and its range? [Completeness, Spec §FR-002]
- [x] CHK003 Is the brief number source for the mod rule defined, including the single-brief case? [Completeness, Spec §Clarifications, §US3]
- [x] CHK004 Is the manifest's variant record defined for both a twist and "none"? [Completeness, Spec §FR-005, §US1]

## Requirement Clarity

- [x] CHK005 Is the seeded draw specified precisely enough to reproduce (generator, seed, weights)? [Clarity, Spec §Clarifications, §FR-002]
- [x] CHK006 Is "map[n mod D]" unambiguous about index 0 meaning remainder 0? [Clarity, Spec §FR-002, §US1]
- [x] CHK007 Is the slot placement rule (template only, exactly once) explicit? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 Is "sheets without variants are unchanged" consistent across FR-005, SC-003 and the edge cases? [Consistency]
- [x] CHK009 Is the refusal code consistent between FR-007, US3 and SC-002? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Can SC-001 (6 twists, 2 none, golden hashes) be checked objectively? [Measurability, Spec §SC-001]
- [x] CHK011 Is SC-004 (same variant every run) testable without timing? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are refusals listed for every malformed table shape (unknown id, duplicate, "none", characters, divisor, map length, empty text, slot without variants, variants without slot)? [Coverage, Spec §US3]
- [x] CHK013 Is the size-limit interaction of variant text addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is a slot marker inside a variant text addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Provenance

- [x] CHK015 Does the spec state that twists can never be applied by editing a prompt? [Coverage, Spec §FR-008]
- [x] CHK016 Is the hand-off to the per-song record (MG-3659) stated without changing its format? [Dependency, Spec §Assumptions]
- [x] CHK017 Is the no-copied-content rule stated for twist texts and test fixtures? [Assumption, Spec §Assumptions]
