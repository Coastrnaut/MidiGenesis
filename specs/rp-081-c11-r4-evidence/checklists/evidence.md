# Evidence Requirements Quality Checklist: Evidence C11-R4 (RP-081)

**Purpose**: Unit tests for the requirements of the C11-R4 evidence task (label reconciliation, note, empty candidate
set, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are the expected labels for all three counted links stated, with their review source? [Completeness, Spec §Clarifications, §SC-001]
- [ ] CHK002 - Is the field change on relabel (`directness`, `directness_worker`, `change`) fully specified? [Completeness, Spec §FR-002, data-model.md]
- [ ] CHK003 - Are the note's required concessions (nondeterminism, root-cause ambiguity) listed? [Completeness, Spec §FR-003]

## Requirement Clarity
- [ ] CHK004 - Is "review label" defined unambiguously when review rounds disagree (latest reviewer in the matrix)? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the limit on how Tam et al. may be used in the note (locator finding only, no effect sizes) stated precisely? [Clarity, Spec §Clarifications]

## Requirement Consistency
- [ ] CHK006 - Is the decision not to upgrade StableToolBench consistent with the C10-C12 directness definition used in RP-078/RP-079, and is the tension flagged for the lead? [Consistency, Spec §Clarifications]
- [ ] CHK007 - Is the PDF cache location (incl. Tam et al.'s arXiv file name) consistent across spec, plan and quickstart? [Consistency, plan.md]

## Acceptance Criteria Quality
- [ ] CHK008 - Are SC-001..SC-004 objectively measurable from `lit/C11.json`, the matrix and the search log? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK009 - Is the end state "implemented, awaiting re-review" the acceptance outcome? [Acceptance Criteria, Spec §FR-006]

## Scenario & Edge Case Coverage
- [ ] CHK010 - Are requirements defined for a scout file appearing before Phase B and for a hash mismatch on a counted link? [Edge Case, Spec §Edge Cases, contracts/reason-check.md]
- [ ] CHK011 - Is it specified that relabelling to 1 direct link does not trigger a no-direct closure? [Coverage, Spec §Edge Cases]

## Non-Functional / Constraints
- [ ] CHK012 - Is the write scope (three lit files; no git writes; feature.json untouched) stated? [Constraint, Spec §FR-005]
- [ ] CHK013 - Is the non-scholarly status of the Tam et al. rebuttals respected (not cited) in the requirements? [Constraint, Spec §Clarifications]

## Notes
- Items are left unchecked for the reviewer.
