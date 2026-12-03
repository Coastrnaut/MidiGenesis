# Argumentation Requirements Quality Checklist: Argument nodes (RP-WP2)

**Purpose**: Unit tests for the requirements of the argument-node package (warrant, counterarguments, traceability,
experiment honesty, edges, manuscript alignment)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults: depth standard, audience author (integration lead).

## Requirement Completeness
- [ ] CHK001 - Are all six node parts named and each given a content rule? [Completeness, Spec §FR-001, contracts/argument-node.md]
- [ ] CHK002 - Is the content of a "concession" defined (what is given up, and how the claim wording changes)? [Gap, Spec §FR-001]
- [ ] CHK003 - Are requirements defined for finalizing the combined thesis wording, not only the pillar table? [Completeness, Spec §FR-006]

## Requirement Clarity
- [ ] CHK004 - Is "warrant" defined clearly enough to separate it from a restatement of the reasons? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "strongest counterargument" selectable by a stated rule? [Clarity, Spec §FR-011]
- [ ] CHK006 - Are the edge relations (supports, depends-on, qualifies) defined with distinct meanings? [Clarity, data-model.md]
- [ ] CHK007 - Is "says no more than its node" operationalized for manuscript sentences? [Ambiguity, Spec §FR-008]

## Requirement Consistency
- [ ] CHK008 - Is the per-claim pipelining (Assumptions) consistent with FR-004's precondition on closed evidence? [Consistency, Spec §FR-004]
- [ ] CHK009 - Is the ban on music-quality claims stated consistently in the thesis, nodes and manuscript requirements? [Consistency, Spec §FR-005, §FR-006]

## Acceptance Criteria Quality
- [ ] CHK010 - Is the SC-002 sample (>=5 nodes) justified as sufficient, or should all 20 be traced? [Measurability, Spec §SC-002]
- [ ] CHK011 - Can SC-005 (no manuscript sentence exceeds its node) be judged objectively? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage
- [ ] CHK012 - Are requirements defined for a claim whose evidence ends blocked or below 2 reasons supported? [Edge Case, Spec §US1 AC2]
- [ ] CHK013 - Is reopening of a node after a later WP1 or adversarial change specified, including dependent nodes? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Are experiment results that are limits of the current system (X2, X3, X5) kept distinct from evidence against the design? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is circular support between claims (A supports B supports A) addressed? [Gap]

## Non-Functional and Process
- [ ] CHK016 - Is reviewer independence for the adversarial check defined (who may not review)? [Clarity, Spec §Assumptions]
- [ ] CHK017 - Is the prohibition on new literature in WP2 stated as a requirement? [Gap, plan.md constraints]

## Dependencies & Assumptions
- [ ] CHK018 - Is the dependency on WP1's `argument_note` documented with what happens if it is missing? [Dependency, plan.md]

## Notes
- `/speckit-implement` reads checklist state but does not modify markers.
