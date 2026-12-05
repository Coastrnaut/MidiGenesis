# Review Checklist: Paper v2 pre-build (RP-184)

**Purpose**: Unit tests for the requirements of the preregistered Paper v2 decision rules, worksheet, draft,
placeholders, briefs and scope limits
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the deliverable is written.

## Requirement Completeness

- [x] CHK001 - Does the spec name every outcome class the rules must cover (Holm-adjusted support, support failing after Holm, null, contrary, not_estimable, not_run, fallback, non-contrast weights, listing-only, optional arms, conflicts, E39 labels, E26 mismatch)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the reason-level grade defined, given that the source register grades claims only? [Gap, Spec §Clarifications]
- [x] CHK003 - Is the aggregation from reason grades to claim grade specified, including claim-level caps? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the worksheet columns enumerated, including the empty result columns to be filled after R6-090? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the treatment of reasons mapped by no entry specified? [Coverage, Spec §FR-005, Edge Cases]
- [x] CHK006 - Are the required parts of each brief (inputs, outputs, blinding, method, pass criteria, forbidden actions) listed? [Completeness, Spec §FR-008]
- [x] CHK007 - Is a deviation procedure defined (where logged, which fields)? [Completeness, Spec §FR-003, Clarifications]

## Requirement Clarity

- [x] CHK008 - Is "mechanical" defined so that the only escape is an explicitly logged deviation? [Clarity, Spec §FR-003]
- [x] CHK009 - Is "strengthens" defined as a concrete change to rubric inputs (a counted link, direct or indirect)? [Clarity, Spec §Clarifications]
- [x] CHK010 - Are "weakens" and "falls" defined as concrete rubric changes (concession flag; grade C or D)? [Clarity, Spec §Clarifications]
- [x] CHK011 - Is the freeze mechanism unambiguous about which bytes are hashed (line endings)? [Ambiguity, Spec §FR-004]
- [x] CHK012 - Is the placeholder syntax and its binding to a schema field defined? [Clarity, Spec §FR-006, FR-007]

## Requirement Consistency

- [x] CHK013 - Is the rule that non-contrast weights never strengthen consistent with the frozen Conventions of experiments-r6.md and with the concession flag on frozen contrary narrowing? [Consistency, Spec §Clarifications]
- [x] CHK014 - Is the combination rule for several entries on one reason consistent with the effect classes (an unaffected entry never cancels a support)? [Consistency, Spec §Clarifications]
- [x] CHK015 - Do the outcome-branch counts agree between the spec's success criteria and the deliverables contract? [Conflict, Spec §SC-004]
- [x] CHK016 - Is the R6-242 claim-table status vocabulary used consistently with the grade rules (newly backed as the only path to a link)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK017 - Can "reproduces all 20 round 2 grades" be checked objectively from the named table? [Measurability, Spec §SC-002]
- [x] CHK018 - Is "no Round 6 number" stated as a checkable criterion? [Measurability, Spec §SC-003, FR-010]
- [x] CHK019 - Is the expected tail effort required to be stated in measurable units? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK020 - Are the incomplete-pack and optional-arm cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is a within-family conflict (support and contrary) given a single outcome? [Edge Case, Spec §US1 scenario 4]
- [x] CHK022 - Is the case of a wording change needed beyond the frozen back-to-the-paper texts addressed? [Edge Case, Spec §Edge Cases]

## Scope, Dependencies and Assumptions

- [x] CHK023 - Are the read-only paths and the concurrent RP-183 files excluded explicitly? [Scope, Spec §FR-010, Plan §Constraints]
- [x] CHK024 - Are the sources of current grades, concessions and schema field names stated as assumptions? [Assumption, Spec §Assumptions]
- [x] CHK025 - Is the rule that schema fields named only in prose are listed for confirmation documented? [Dependency, Spec §Assumptions]
- [x] CHK026 - Is the 15-word quotation limit and the no-attribution rule stated? [Scope, Spec §FR-010]

## Notes

- Reviewed 2026-12-05 by the research agent (autonomous rule). Fixed before ticking: CHK011 (FR-004 now names the
  committed blob as the hashed bytes), CHK015 (SC-004 now six branches, matching the contract), CHK023 and CHK026
  (FR-010 names the RP-183 files and the no-attribution rule). 26/26 met.
