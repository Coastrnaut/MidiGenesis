# Argumentation Requirements Quality Checklist: Argument nodes (RP-WP2)

**Purpose**: Unit tests for the requirements of the argument-node package (warrant, counterarguments, traceability,
experiment honesty, edges, manuscript alignment)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults: depth standard, audience author (integration lead).

## Requirement Completeness
- [x] CHK001 - Are all six node parts named and each given a content rule? [Completeness, Spec §FR-001, contracts/argument-node.md] (Met: FR-001 names the six parts; content rules in FR-002 (warrant), FR-011 (counterargument rule, rebuttal or concession), FR-005 (experiments with actual result), data-model.md (edges with justification) and the contract template; reviewed 2026-12-03)
- [x] CHK002 - Is the content of a "concession" defined (what is given up, and how the claim wording changes)? [Gap, Spec §FR-001] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 defines a concession (what is given up; claim wording or a qualifier changes))
- [x] CHK003 - Are requirements defined for finalizing the combined thesis wording, not only the pillar table? [Completeness, Spec §FR-006] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 sets the thesis finality rule (conjunction of pillar statements no stronger than member nodes; after all 20 checks; T029 aligns the manuscript))

## Requirement Clarity
- [x] CHK004 - Is "warrant" defined clearly enough to separate it from a restatement of the reasons? [Clarity, Spec §FR-002] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 requires a joining clause beyond listing R1-R4; delivered warrants mostly lack it (convergence task T046))
- [x] CHK005 - Is "strongest counterargument" selectable by a stated rule? [Clarity, Spec §FR-011] (Met: FR-011 and the session-2026-12-03 clarification give the rule (defeats most reasons; ties to music evidence))
- [x] CHK006 - Are the edge relations (supports, depends-on, qualifies) defined with distinct meanings? [Clarity, data-model.md] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 defines supports/depends on/qualifies and their inverses and names non-inferential links)
- [x] CHK007 - Is "says no more than its node" operationalized for manuscript sentences? [Ambiguity, Spec §FR-008] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 gives the sentence test (maps to a field, keeps qualifiers, no wider scope, no can-to-result, no quality claim))

## Requirement Consistency
- [x] CHK008 - Is the per-claim pipelining (Assumptions) consistent with FR-004's precondition on closed evidence? [Consistency, Spec §FR-004] (Met: FR-004 is per claim and the Assumptions pipeline per claim; tasks.md preconditions are per claim (RP-(38+4(c-1))..+3))
- [x] CHK009 - Is the ban on music-quality claims stated consistently in the thesis, nodes and manuscript requirements? [Consistency, Spec §FR-005, §FR-006] (Met after fix: FR-005, FR-006, the contract rule and FR-008 already agreed; spec.md Clarifications, Checklist review 2026-12-03 states the ban for node fields explicitly)

## Acceptance Criteria Quality
- [x] CHK010 - Is the SC-002 sample (>=5 nodes) justified as sufficient, or should all 20 be traced? [Measurability, Spec §SC-002] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 takes one node per pillar and extends to the whole pillar on any untraced statement)
- [x] CHK011 - Can SC-005 (no manuscript sentence exceeds its node) be judged objectively? [Measurability, Spec §SC-005] (Met after fix: the CHK007 test in spec.md Clarifications, Checklist review 2026-12-03 makes SC-005 a per-sentence count recorded in status.md)

## Scenario and Edge Case Coverage
- [x] CHK012 - Are requirements defined for a claim whose evidence ends blocked or below 2 reasons supported? [Edge Case, Spec §US1 AC2] (Met after fix: US1 AC2 plus spec.md Clarifications, Checklist review 2026-12-03 (node still written; wording keeps only what supported reasons carry; qualifiers name the gaps))
- [x] CHK013 - Is reopening of a node after a later WP1 or adversarial change specified, including dependent nodes? [Coverage, Spec §Edge Cases] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 names the reopen triggers and the re-check of every node with an edge to it)
- [x] CHK014 - Are experiment results that are limits of the current system (X2, X3, X5) kept distinct from evidence against the design? [Coverage, Spec §Edge Cases] (Met: Edge Cases state limits (X2 ceiling, X5 overlap loss, X3 mapping) as system limits; nodes label them, e.g. C08 "X5 (limit)", C03 "X1 (for, limited)")
- [x] CHK015 - Is circular support between claims (A supports B supports A) addressed? [Gap] (Met: Edge Cases forbid circular support (relabel to qualifies or drop); T028/T041 found no mutual-support pair)

## Non-Functional and Process
- [x] CHK016 - Is reviewer independence for the adversarial check defined (who may not review)? [Clarity, Spec §Assumptions] (Met: Assumptions (separate agent or person who did not write the node) and research.md (fresh agent given only node, matrix, counterarguments))
- [x] CHK017 - Is the prohibition on new literature in WP2 stated as a requirement? [Gap, plan.md constraints] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 makes "no new literature in WP2" a requirement and routes new sources to WP1 or red-team owners)

## Dependencies & Assumptions
- [x] CHK018 - Is the dependency on WP1's `argument_note` documented with what happens if it is missing? [Dependency, plan.md] (Met after fix: spec.md Clarifications, Checklist review 2026-12-03 sets the missing-note fallback (matrix rows and lit/C##.json, gap marked, no pass until the note exists))

## Notes
- `/speckit-implement` reads checklist state but does not modify markers.
