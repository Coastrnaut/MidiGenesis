# Argument Node Requirements Quality Checklist: C01 (RP-118)

**Purpose**: Unit tests for the requirements of the C01 argument node (six fields, traceability, counterargument,
experiments, edges, word limit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / adversarial reviewer. `/speckit-implement` reads
checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are all six node fields named, with the content each must hold? [Completeness, Spec §FR-001, contracts/c01-node.md]
- [ ] CHK002 - Are the qualifiers the node must state enumerated (general-purpose LLMs, one small preprint comparison, no compiler study, X1 scope)? [Completeness, contracts/c01-node.md §3]
- [ ] CHK003 - Is the list of candidate edge targets (C02, C03, C07, C15-C18, C20) and the treatment of each provisional edge specified? [Completeness, Spec §FR-007, research.md D5]

## Requirement Clarity
- [ ] CHK004 - Is the two-clause final wording defined clearly enough to say which reasons support which clause? [Clarity, Spec §Clarifications, research.md D1]
- [ ] CHK005 - Is "strongest counterargument" selected by a stated rule (defeats most reasons; music evidence on ties)? [Clarity, Spec §FR-006]
- [ ] CHK006 - Is the word-count method (field bodies, citation keys counted, headings excluded, hard 275) unambiguous? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "traceable" defined by allowed source types (matrix row, counterargument entry, experiment result)? [Clarity, Spec §FR-004]

## Requirement Consistency
- [ ] CHK008 - Is the six-field requirement consistent with the umbrella contract's extra "Check" line, and is that line excluded from the count? [Consistency, data-model.md]
- [ ] CHK009 - Is "cite only matrix-counted links" consistent with naming pending merged links? [Consistency, Spec §FR-011, §Edge Cases]
- [ ] CHK010 - Are experiment-to-claim mappings (X3 C03/C16, X4 C07, X5 C08, X6 C13, X7 C14) consistent with `experiments.md` RQ labels? [Consistency, Spec §Clarifications]
- [ ] CHK011 - Is the ledger acceptance (node in argument-map.md, adversarial check, manuscript update) reconciled with this feature's narrower scope (own file only)? [Conflict, Spec §Assumptions]

## Acceptance Criteria Quality
- [ ] CHK012 - Can SC-003 (0 untraced statements) be judged objectively by a line-by-line trace? [Measurability, Spec §SC-003]
- [ ] CHK013 - Can SC-004 (every provisional edge confirmed, revised or dropped) be judged from the node alone? [Measurability, Spec §SC-004]

## Scenario & Edge Case Coverage
- [ ] CHK014 - Is the reopen requirement defined if the evidence tasks or re-review change C01's wording after the node is written? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is circular support (e.g., C01 supports C17 while C17 supports C01) prohibited with a stated resolution? [Edge Case, research.md D5]
- [ ] CHK016 - Are results that cut against the claim (X2 tie, no LLM path) required to be stated, not omitted? [Coverage, Spec §FR-005]

## Non-Functional / Constraints
- [ ] CHK017 - Is the prohibition on music-quality claims stated as a requirement? [Constraint, Spec §FR-009]
- [ ] CHK018 - Are the no-edit rule for `argument-map.md` and the no-git rule stated? [Constraint, Spec §FR-008]
- [ ] CHK019 - Is the dependency on RP-038..RP-041 and the lead's "proceed" stated as a gate? [Dependency, Spec §FR-010]

## Notes
- Items are left unchecked for the reviewer.
