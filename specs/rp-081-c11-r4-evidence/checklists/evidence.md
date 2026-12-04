# Evidence Requirements Quality Checklist: Evidence C11-R4 (RP-081)

**Purpose**: Unit tests for the requirements of the C11-R4 evidence task (label reconciliation, note, empty candidate
set, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are the expected labels for all three counted links stated, with their review source? [Completeness, Spec §Clarifications, §SC-001] (Met: Clarification 1 and SC-001: StableToolBench indirect (independent-review-1), Chen direct and Tam indirect (independent-rereview-a))
- [x] CHK002 - Is the field change on relabel (`directness`, `directness_worker`, `change`) fully specified? [Completeness, Spec §FR-002, data-model.md] (Met: FR-002, Clarification 2 and data-model.md: directness, directness_worker, change note)
- [x] CHK003 - Are the note's required concessions (nondeterminism, root-cause ambiguity) listed? [Completeness, Spec §FR-003] (Met: FR-003 and User Story 2: nondeterminism (Atil et al.) and root-cause ambiguity (Cemri et al.))

## Requirement Clarity
- [x] CHK004 - Is "review label" defined unambiguously when review rounds disagree (latest reviewer in the matrix)? [Clarity, Spec §Clarifications] (Met: Clarification 1: latest reviewer in the matrix reviewer column; checklist-review Clarification for later rounds)
- [x] CHK005 - Is the limit on how Tam et al. may be used in the note (locator finding only, no effect sizes) stated precisely? [Clarity, Spec §Clarifications] (Met: Clarification 4: Tam et al. limited to its locator finding, no effect sizes)

## Requirement Consistency
- [x] CHK006 - Is the decision not to upgrade StableToolBench consistent with the C10-C12 directness definition used in RP-078/RP-079, and is the tension flagged for the lead? [Consistency, Spec §Clarifications] (Met: Clarification 3: review label wins, tension flagged in the screening row for the lead (row 34); later upgraded in round 3)
- [x] CHK007 - Is the PDF cache location (incl. Tam et al.'s arXiv file name) consistent across spec, plan and quickstart? [Consistency, plan.md] (Met: Lead-decision Clarification (docs/pdf), plan.md Technical Context and quickstart step 3 name arxiv-2408.02442.pdf)

## Acceptance Criteria Quality
- [x] CHK008 - Are SC-001..SC-004 objectively measurable from `lit/C11.json`, the matrix and the search log? [Measurability, Spec §SC-001..SC-004] (Met: checklist-review Clarification names the file and check for each SC)
- [x] CHK009 - Is the end state "implemented, awaiting re-review" the acceptance outcome? [Acceptance Criteria, Spec §FR-006] (Met: FR-006: ends implemented, awaiting re-review)

## Scenario & Edge Case Coverage
- [x] CHK010 - Are requirements defined for a scout file appearing before Phase B and for a hash mismatch on a counted link? [Edge Case, Spec §Edge Cases, contracts/reason-check.md] (Met: Edge Cases (RP-078 merge procedure) and contracts/reason-check.md step 3 (hash mismatch logged))
- [x] CHK011 - Is it specified that relabelling to 1 direct link does not trigger a no-direct closure? [Coverage, Spec §Edge Cases] (Met: Edge Cases: 1 direct link meets the rule, no no-direct closure)

## Non-Functional / Constraints
- [x] CHK012 - Is the write scope (three lit files; no git writes; feature.json untouched) stated? [Constraint, Spec §FR-005] (Met: FR-005: three lit files, no git writes, feature.json untouched)
- [x] CHK013 - Is the non-scholarly status of the Tam et al. rebuttals respected (not cited) in the requirements? [Constraint, Spec §Clarifications] (Met: Clarification 4: the note cites no non-scholarly source)

## Notes
- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
