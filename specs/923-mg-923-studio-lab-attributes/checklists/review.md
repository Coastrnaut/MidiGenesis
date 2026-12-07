# Requirements Review Checklist: `studio lab attributes` (MG-923)

**Purpose**: Reviewer check of requirement quality (equivalence with e56/e57/e63 and corpus.key_met, CLI contract,
refusals, no-peek inputs, real-shaped inputs, determinism) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Are all Python functions being replaced (corpus.key_met, corpus.brief_targets, e56 verdicts/passes, e57 judge/share, e63 brief_attrs/text_attrs/verdicts/score) named with their files? [Completeness, Spec §Input, FR-003..FR-007, US2]
- [x] CHK002 Are the realised values' source fields in the adherence document named? [Completeness, Spec §FR-002, FR-014]
- [x] CHK003 Is the neutral plan given verbatim? [Completeness, Spec §FR-002]
- [x] CHK004 Are output fields, their order per rule and null rules documented? [Completeness, Spec §FR-001, FR-007, data-model.md]
- [x] CHK005 Is the catalog registration specified for both hosts with envelope, exit codes, schemas, side effect and examples? [Completeness, Spec §FR-008]
- [x] CHK006 Are the generated documents and the generator-only rule stated? [Completeness, Spec §FR-008]
- [x] CHK007 Are all three brief forms and how a row is picked specified? [Completeness, Spec §US2]

## Requirement Clarity

- [x] CHK008 Is "dev sidecars" defined as a concrete input set? [Clarity, Spec §Assumptions, FR-013]
- [x] CHK009 Are the tolerances (0.5 BPM, exact metre text) stated and fixed? [Clarity, Spec §FR-004, Assumptions]
- [x] CHK010 Is "stated" defined per rule (truthy for e57, text-sourced for e63, not null for e56)? [Clarity, Spec §FR-004..FR-006]
- [x] CHK011 Is the church-mode rule of key_met precise (scale pitch-class sets) and the major/minor rule (tonic and family)? [Clarity, Spec §FR-003, Edge Cases]

## Requirement Consistency

- [x] CHK012 Do the refusal exit codes in User Story 3, the edge cases and the contract agree? [Consistency, Spec §US3, Edge Cases, contract]
- [x] CHK013 Is the e56 realised-value choice consistent between Clarifications, FR-006 and the data model? [Consistency, Spec §Clarifications, FR-006]
- [x] CHK014 Are the test names identical in the spec, plan and the round plan's acceptance? [Consistency, Spec §SC-005, plan]

## Acceptance Criteria Quality

- [x] CHK015 Is equivalence measurable as per-field identity on a named case set with minimum counts? [Measurability, Spec §SC-001, SC-002]
- [x] CHK016 Is determinism measurable across runs and hosts? [Measurability, Spec §SC-003]
- [x] CHK017 Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1-3]

## Scenario and Edge Case Coverage

- [x] CHK018 Are no tonic, unparsable realised key, church mode, unknown mode, non-numeric tempo and nothing stated covered? [Coverage, Spec §Edge Cases]
- [x] CHK019 Are missing options, non-JSON brief, wrong brief form and unknown prompt id covered with codes? [Coverage, Spec §US2, US3]
- [x] CHK020 Is the e56 declared-key path covered? [Coverage, Spec §US1-3, FR-006]

## Non-Functional, No-Peek and Real-Shaped Inputs

- [x] CHK021 Are allowed inputs restricted to D and S classes, excluding registered inputs, the held-out sidecar, the holdout and its backup? [Coverage, Spec §FR-012, FR-013]
- [x] CHK022 Is condition 9 applied: every adherence field read is checked present in real `studio adherence` output? [Coverage, Spec §FR-014]
- [x] CHK023 Are output privacy and determinism rules stated? [Non-Functional, Spec §FR-009]
- [x] CHK024 Are offline and read-only behaviour stated? [Non-Functional, Spec §FR-010]
- [x] CHK025 Is the Qt-free core placement stated? [Constraint, Spec §FR-011]

## Dependencies and Assumptions

- [x] CHK026 Is the predecessor (MG-752) stated? [Dependency, Spec §Assumptions]
- [x] CHK027 Is it stated that the Python stays unchanged in this feature? [Dependency, Spec §FR-015]
- [x] CHK028 Is the "Python raises" behaviour for an unknown mode mapped to a refusal and stated? [Assumption, Spec §Edge Cases, research.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Review 2026-12-07: CHK012 failed first (an invalid `--plan` had a contract code but no scenario): User Story 3
  scenario 5 added. CHK013 failed first (the data model did not say what e56 reports as realised): data-model.md now
  states it. All 28 items then pass.
