# Review Rule Requirements Checklist: MG-3691 generator-171 provenance

**Purpose**: Unit tests for the requirements of the trace-derived decision-171 label (trace pinning and joining,
generator and post-edit definitions, the attack-count policy switch, rule versioning, refusal reasons, tests).
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met in spec, plan or contracts; it does not
mean the implementation is done. Reviewed by the feature agent before analyze (CLAUDE.md checklist rule).

## Requirement Completeness

- [x] CHK001 - Is the source of the traces (contract field, fallback switch, precedence) specified? [Spec §Clarifications, FR-002]
- [x] CHK002 - Are the accepted trace file shapes (single trace, list, chart-tool result, replace scopes) listed? [Spec §Clarifications, data-model.md]
- [x] CHK003 - Is the joining rule (before/after hashes, grouping of one edit's traces, path from parent to final) defined? [Spec §Clarifications, FR-003]
- [x] CHK004 - Is every label value (gen171, gen171+post-edit, none, refused) defined with its condition? [Spec §FR-006]
- [x] CHK005 - Is every refusal reason named with its wording? [contracts/accept-gen171.md]
- [x] CHK006 - Are the fields of the verdict's gen171 section defined, including the cap on listed post edits? [Spec §FR-010, data-model.md]
- [x] CHK007 - Is the batch path's behaviour specified? [Spec §FR-013, Clarifications]

## Requirement Clarity

- [x] CHK008 - Is "generator directive" defined by an exact list of non-generator ops? [Spec §FR-004]
- [x] CHK009 - Is "generator note" defined, including how it is followed through later edits? [Spec §Clarifications]
- [x] CHK010 - Is "post edit" defined by fields (pitch, duration, removal) and explicitly excluding onset and velocity? [Spec §FR-005]
- [x] CHK011 - Is "later" defined both across edits and inside one trace that mixes directive kinds? [Spec §Clarifications]
- [x] CHK012 - Is "lane" defined, including the mapping from lane code to the track name used by attack counts? [Spec §Clarifications]
- [x] CHK013 - Is the attack-count reference (parent, not O) stated, with O counts report-only? [Spec §FR-007, FR-009]

## Requirement Consistency

- [x] CHK014 - Is the exemption scope (generator lanes only) consistent between FR-007, the clarifications and the edge cases? [Spec §FR-007]
- [x] CHK015 - Is the statement that a refused label never makes an error verdict consistent across stories, FR-002 and the contract? [Spec §US3, FR-002]
- [x] CHK016 - Is the unchanged rules stamp consistent with the new rule-version row? [Spec §FR-011, FR-012]
- [x] CHK017 - Does the post-edit switch keep the label unchanged under both values in every section that mentions it? [Spec §Clarifications, US2, FR-008]

## Acceptance Criteria Quality

- [x] CHK018 - Does each planted case (pure, re-pitched, shortened, velocity-only, no trace, wrong hash, non-joining) have a stated expected label and verdict effect? [Spec §US1-US3, SC-001..SC-003]
- [x] CHK019 - Is the rule-version outcome measurable (rule id in rule hashes, reprover version name)? [Spec §SC-004]
- [x] CHK020 - Is the effect on existing tests stated? [Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK021 - Are steps with no generator directive covered? [Spec §Edge Cases]
- [x] CHK022 - Are consecutive generator edits covered (not post edits)? [Spec §Edge Cases]
- [x] CHK023 - Are same-source steps (parent source equals final source) covered? [Spec §Clarifications, Edge Cases]
- [x] CHK024 - Is a count change on a non-generator lane of a gen171 step covered? [Spec §Edge Cases]
- [x] CHK025 - Is a chart-tool result without a trace covered? [Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK026 - Are offline operation, process starts and the Qt-free core stated? [Spec §FR-014, plan Constitution Check]
- [x] CHK027 - Is the known limit (generator output written through chart-write reads as none) recorded as an assumption? [Spec §Assumptions]
- [x] CHK028 - Is the pending owner ruling on 171's scope reflected as a switch with a conservative default? [Spec §Context, FR-008]
- [x] CHK029 - Are predecessor dependencies (MG-3649 trace schema, MG-3644 generator output, MG-3640) named? [Spec §Input]

## Notes

- Gaps found in review and fixed in spec.md before ticking: the exemption applies per generator lane only (CHK014,
  CHK024); a mixed morph counts explicit pitch or duration changes as post edits (CHK011); the lane-to-track mapping
  through the existing reader (CHK012).
