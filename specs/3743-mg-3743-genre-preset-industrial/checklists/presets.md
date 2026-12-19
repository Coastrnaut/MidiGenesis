# Requirements Quality Checklist: industrial and metal presets; honest genre adherence

**Purpose**: Unit tests for the requirements of MG-3743 (preset catalogue, prompt words, adherence item)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all preset fields that define a preset (tempo band, key, form, roles, engines, instruments, groove) required for both new presets? [Completeness, Spec §FR-001, research.md R1]
- [ ] CHK002 Is every prompt phrase that must select each new preset listed? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the list of genre words without a preset, with their suggestions, documented somewhere a reviewer can read? [Completeness, Spec §FR-005, research.md R2]
- [ ] CHK004 Are the weight profile basis and the protection of the `industrial` analysis profile name stated? [Completeness, Spec §FR-004]
- [ ] CHK005 Is the documentation update (engines guide) a stated requirement? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK006 Are the requested, actual and reason texts of the unmatched genre item specified exactly? [Clarity, Spec §FR-006, contracts/adherence-genre-item.md]
- [ ] CHK007 Is "general genre traits only" made checkable (no artist, band, work or recording named)? [Clarity, Spec §FR-001]
- [ ] CHK008 Is "byte-identical" defined with a concrete comparison (which presets, which seed, against what record)? [Clarity, Spec §SC-003]

## Requirement Consistency

- [ ] CHK009 Is the item's soft weight consistent between the clarifications, FR-006 and the acceptance scenarios? [Consistency, Spec §Clarifications, §FR-006]
- [ ] CHK010 Do the ambiguous words ("electronic", "folk", ...) stay non-selecting in every section while becoming reported words? [Consistency, Spec §Edge Cases, §FR-005]
- [ ] CHK011 Are the preset ids used identically in the spec, plan, research and contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Does each of AC-1, AC-2 and AC-3 of the ledger map to a measurable success criterion? [Acceptance Criteria, Spec §SC-001..SC-003]
- [ ] CHK013 Is "below 1.0" tied to a planted prompt and piece with a known tempo so the result is deterministic? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK014 Is the no-genre-word prompt covered with an explicit "unchanged output" outcome? [Coverage, Spec §US2 scenario 3]
- [ ] CHK015 Are overlapping matches ("industrial metal" vs "metal") and several unmatched words addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is the case of a prompt that matches a preset (no reason key) specified? [Coverage, Spec §US2 scenario 4]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 Is the prompt-resolution time limit for long prompts kept as a stated constraint? [Non-Functional, plan.md Technical Context]
- [ ] CHK018 Are the predecessor (MG-635) and the assumption that no calibrated bands are added documented? [Assumption, Spec §Assumptions]
- [ ] CHK019 Is the determinism of the unmatched-word check (fixed list, no fuzzy guess) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
