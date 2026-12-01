# Result Summaries Requirements Quality Checklist: MG-475

**Purpose**: Reviewer audit of the MG-475 requirements (outcomes and reasons, artifact preservation, accurate plain text, regression, revision invariants, network, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked; `/speckit-implement` reads them but never changes the markers.

## Requirement Completeness

- [ ] CHK001 - Are all outcomes (accepted, rejected, revision requested, withdrawn, waiting) and all withdrawn causes enumerated? [Completeness, Spec §FR-002, §Assumptions]
- [ ] CHK002 - Is the reason source defined for every outcome and cause? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK003 - Are results without a candidate (summarized, quarantined) included? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the artifact references of each line enumerated (record, version, branch, patch)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is the outcome precedence order unambiguous when several records apply? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK006 - Is the "no reason recorded" wording fixed? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is the grouping and ordering of lines defined? [Clarity, Spec §FR-001, §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the result-summary quotation consistent with MG-455 (heading and disclaimer)? [Consistency, Spec §FR-006]
- [ ] CHK009 - Are withdrawn causes consistent with MG-364 and MG-365 semantics (labels and rebases do not delete candidates)? [Consistency, Spec §Dependency]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "preserve full structured artifacts" be verified objectively (load and verify every reference; record counts unchanged)? [Measurability, Spec §SC-002]
- [ ] CHK011 - Can "plain text summary accurate" be verified against a field oracle? [Measurability, Spec §SC-001, §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are empty sessions, stale-then-rejected and approved successors covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Are damaged records and read-only workspaces covered? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK014 - Are "stores nothing", "no network" and "no Qt in core" stated? [Spec §NFR-001]
- [ ] CHK015 - Is the performance target quantified? [Clarity, Spec §NFR-002]
- [ ] CHK016 - Are keyboard access, spoken names and outcome words (non-colour) required? [Coverage, Spec §FR-008]
- [ ] CHK017 - Is it stated that transcripts and raw responses are never read? [Privacy, Gap resolved by Spec §Dependency]

## Dependencies, Invariants and Evidence

- [ ] CHK018 - Is it stated that summarizing never changes decisions, candidates or branch heads? [Spec §Dependency, §SC-002]
- [ ] CHK019 - Are prior regressions identified (candidate store, guided decisions, conflict resolution, invalidation)? [Dependency, Plan §Testing]
- [ ] CHK020 - Is the shared candidate-outcome seam with MG-473 documented? [Dependency, Plan §Divergence note]
- [ ] CHK021 - Is the expected evidence identified (red phase, targeted runs, mock labelling)? [Traceability, Plan §Testing]

## Notes

- 21 items, all unchecked for the lead's review.
