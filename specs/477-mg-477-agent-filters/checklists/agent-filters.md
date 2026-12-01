# Agent Filters Requirements Quality Checklist: MG-477

**Purpose**: Unit tests for the requirements of MG-477 (filter semantics, counts, keyboard access, read-only invariants, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Depth: standard; audience: lead reviewer (autonomous defaults, no interactive answers).

## Requirement Completeness

- [ ] CHK001 - Are all five facets (role, section, track, status, provider) defined with their exact value sets and labels? [Completeness, Spec §FR-002, data-model.md]
- [ ] CHK002 - Is the source of every agent record field specified as a durable record (session, task, assignment) rather than a derived guess? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are requirements defined for sessions of every status, including completed and cancelled ones? [Completeness, Spec §FR-010]
- [ ] CHK004 - Is the empty-workspace state (no sessions, no tasks) specified with its summary text? [Gap, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is the combination rule (OR within a facet, AND across facets) stated unambiguously, including multi-valued tracks? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "count" defined precisely for a facet that already has a selection? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK007 - Are the values "Whole song" and "All tracks" defined as exact matches rather than expansions? [Clarity, Spec §Edge Cases]
- [ ] CHK008 - Is the summary sentence and its relation to the listed rows specified exactly? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 - Is the provider naming rule consistent with the MG-483 rule that a missing profile is never substituted? [Consistency, Spec §FR-006]
- [ ] CHK010 - Are status names consistent with the nine MG-357 lifecycle states used elsewhere in the studio? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 - Can "counts reflect actual visible records" be verified objectively with an oracle independent of the implementation? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK012 - Is the performance target quantified with a record count and time bound? [Measurability, Spec §NFR-001]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are requirements defined for unreadable (damaged) sessions and how they affect totals? [Coverage, Spec §FR-009]
- [ ] CHK014 - Is the behaviour of selected values that disappear after Refresh specified? [Edge Case, Spec §FR-010]
- [ ] CHK015 - Is the read-only (second instance) workspace case addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional: Accessibility, Privacy, Network, Durability

- [ ] CHK016 - Are keyboard paths specified for every action (move between facets, toggle, clear, refresh) with explicit shortcuts? [Coverage, Spec §FR-008]
- [ ] CHK017 - Is the requirement that no state is conveyed by colour alone stated for rows and choices? [Accessibility, Spec §US3]
- [ ] CHK018 - Is the result-count announcement requirement aligned with the status-message guidance (whole sentence)? [Accessibility, research.md]
- [ ] CHK019 - Is it explicit that filtering writes no record, sends no request and moves no task (lock and revision invariants untouched)? [Coverage, Spec §FR-007, §SC-005]
- [ ] CHK020 - Is it stated that no credential or personal data is shown (provider profile ids and labels only)? [Privacy, Spec §FR-006]

## Dependencies, Assumptions, Evidence

- [ ] CHK021 - Is the independence from the parallel MG-467..476 features documented (no dependency on unmerged work)? [Dependency, Spec §Dependency]
- [ ] CHK022 - Are regression expectations for existing session, assignment and approval inbox behaviour documented? [Gap]
- [ ] CHK023 - Is the evidence expected (red phase, targeted Release and core-only runs, no human or screen-reader claims) documented? [Traceability, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Gaps found while writing this checklist were
  resolved in spec.md (FR-010 and the Clarifications); CHK022 is answered in tasks.md (regression runs).
