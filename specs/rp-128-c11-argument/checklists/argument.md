# Argument Node Requirements Quality Checklist: C11 (RP-128)

**Purpose**: Unit tests for the requirements of the C11 argument node (six fields, traceability, counterargument,
experiments, edges, word limit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / adversarial reviewer. `/speckit-implement` reads
checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are all six node fields named, with the content each must hold? [Completeness, Spec §FR-001, contracts/c11-node.md]
- [ ] CHK002 - Are the qualifiers the node must state enumerated (no layer evaluation, fixed format as treatment, budget documented only, tokenizer dependence, pinned versions, client-side control only)? [Completeness, contracts/c11-node.md §3]
- [ ] CHK003 - Are the candidate edge targets (C10, C04, C12, C20, C13) and the treatment of the map's group edge "C10-C12 bound the cost of P3" specified? [Completeness, Spec §FR-007, research.md D5]
- [ ] CHK004 - Is the experiments field required to say that X1-X7 include no provider and that RQ11 is blocked? [Completeness, Spec §FR-005]

## Requirement Clarity
- [ ] CHK005 - Is "design rationale" defined so the final wording cannot be read as an empirical result? [Clarity, Spec §Clarifications, research.md D1]
- [ ] CHK006 - Is X1's role ("precondition", not evidence) stated precisely enough to prevent it being read as support? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the permitted use of P1a (once, exploratory, unmatched) unambiguous? [Clarity, Spec §FR-005]
- [ ] CHK008 - Is the word-count method (field bodies, citation keys included, headings excluded, hard limit 275) defined? [Clarity, Spec §Clarifications, §FR-002]

## Requirement Consistency
- [ ] CHK009 - Is the final wording consistent with `lit/C11.json` revised_claim and the round-2 reviewer verdict? [Consistency, contracts/c11-node.md §1]
- [ ] CHK010 - Are the counterargument requirements consistent with the umbrella "strongest = defeats the most reasons" rule? [Consistency, Spec §FR-006]
- [ ] CHK011 - Is the rule "cite only matrix-counted links" consistent with the evidence features leaving merged links unreviewed? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality
- [ ] CHK012 - Can SC-003 (0 untraced statements) be judged objectively with the quickstart trace? [Measurability, Spec §SC-003, quickstart.md]
- [ ] CHK013 - Can SC-004 (every provisional P5 edge touching C11 confirmed, revised or dropped) be judged from the node alone? [Measurability, Spec §SC-004]

## Scenario & Edge Case Coverage
- [ ] CHK014 - Is it specified what happens if C11's revised wording changes after the node is written? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is circularity between edges (e.g. C11 supports C12 while C12 supports C11) excluded by requirement? [Coverage, Spec §User Story 3]
- [ ] CHK016 - Is the remote-serving limit (client cannot verify what is served) required to be conceded rather than rebutted? [Coverage, research.md D3]

## Non-Functional / Constraints
- [ ] CHK017 - Is the write scope (only `argument-nodes/C11.md`; `argument-map.md` untouched; no git writes) stated? [Constraint, Spec §FR-008]
- [ ] CHK018 - Is the prohibition on "local or remote is better" and "layer evaluated" wording stated? [Constraint, Spec §FR-009]
- [ ] CHK019 - Is the dependency on RP-078..RP-081 being implemented before writing stated? [Dependency, Spec §FR-010]

## Notes
- Items are left unchecked for the reviewer.
