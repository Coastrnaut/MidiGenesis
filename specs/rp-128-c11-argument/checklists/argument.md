# Argument Node Requirements Quality Checklist: C11 (RP-128)

**Purpose**: Unit tests for the requirements of the C11 argument node (six fields, traceability, counterargument,
experiments, edges, word limit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / adversarial reviewer. `/speckit-implement` reads
checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are all six node fields named, with the content each must hold? [Completeness, Spec §FR-001, contracts/c11-node.md] (Met: FR-001 names the six fields; contracts/c11-node.md items 1-6 give the content of each)
- [x] CHK002 - Are the qualifiers the node must state enumerated (no layer evaluation, fixed format as treatment, budget documented only, tokenizer dependence, pinned versions, client-side control only)? [Completeness, contracts/c11-node.md §3] (Met: contracts/c11-node.md item 3 enumerates them; checklist-review Clarification reads pinned as recorded versions after code alignment)
- [x] CHK003 - Are the candidate edge targets (C10, C04, C12, C20, C13) and the treatment of the map's group edge "C10-C12 bound the cost of P3" specified? [Completeness, Spec §FR-007, research.md D5] (Met: Clarification 4 and research.md D5 list C10, C04, C12, C20, C13 and the P3 group edge; checklist-review Clarification records the revised edges)
- [x] CHK004 - Is the experiments field required to say that X1-X7 include no provider and that RQ11 is blocked? [Completeness, Spec §FR-005] (Met: FR-005: X1-X7 include no provider, RQ11 blocked)

## Requirement Clarity
- [x] CHK005 - Is "design rationale" defined so the final wording cannot be read as an empirical result? [Clarity, Spec §Clarifications, research.md D1] (Met: Clarification 1 and checklist-review Clarification (research.md D1): reasons from evidence about the parts, never measured, node says untested)
- [x] CHK006 - Is X1's role ("precondition", not evidence) stated precisely enough to prevent it being read as support? [Clarity, Spec §Clarifications] (Met: Clarification 2: X1 only as a precondition (compile stage adds no run-to-run variance))
- [x] CHK007 - Is the permitted use of P1a (once, exploratory, unmatched) unambiguous? [Clarity, Spec §FR-005] (Met: FR-005 and Clarification 2: P1a at most once, exploratory and unmatched)
- [x] CHK008 - Is the word-count method (field bodies, citation keys included, headings excluded, hard limit 275) defined? [Clarity, Spec §Clarifications, §FR-002] (Met: Clarification 3 and FR-002: field bodies, citation keys in, headings out, hard limit 275; quickstart step 2)

## Requirement Consistency
- [x] CHK009 - Is the final wording consistent with `lit/C11.json` revised_claim and the round-2 reviewer verdict? [Consistency, contracts/c11-node.md §1] (Met: contracts/c11-node.md item 1 and Clarification 1; checklist-review Clarification: later revised_claim changes governed by review rounds)
- [x] CHK010 - Are the counterargument requirements consistent with the umbrella "strongest = defeats the most reasons" rule? [Consistency, Spec §FR-006] (Met: FR-006 (defeats the most reasons); checklist-review Clarification: RP-148 red-team counterargument supersedes the register entry)
- [x] CHK011 - Is the rule "cite only matrix-counted links" consistent with the evidence features leaving merged links unreviewed? [Consistency, Spec §FR-011] (Met: Lead-decision Clarification and FR-011: only matrix-counted links as support, pending items named as pending)

## Acceptance Criteria Quality
- [x] CHK012 - Can SC-003 (0 untraced statements) be judged objectively with the quickstart trace? [Measurability, Spec §SC-003, quickstart.md] (Met: quickstart.md step 3 trace against matrix counted rows, counterarguments.md and experiments.md; checklist-review Clarification on what traces)
- [x] CHK013 - Can SC-004 (every provisional P5 edge touching C11 confirmed, revised or dropped) be judged from the node alone? [Measurability, Spec §SC-004] (Met: SC-004 and contracts/c11-node.md item 6: the Edges field states confirmed, revised or dropped per edge)

## Scenario & Edge Case Coverage
- [x] CHK014 - Is it specified what happens if C11's revised wording changes after the node is written? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: the node is reopened)
- [x] CHK015 - Is circularity between edges (e.g. C11 supports C12 while C12 supports C11) excluded by requirement? [Coverage, Spec §User Story 3] (Met: User Story 3 and Assumptions: no edge used as support both ways)
- [x] CHK016 - Is the remote-serving limit (client cannot verify what is served) required to be conceded rather than rebutted? [Coverage, research.md D3] (Met: research.md D3 and checklist-review Clarification: remote-serving and below-the-layer limits conceded, not rebutted)

## Non-Functional / Constraints
- [x] CHK017 - Is the write scope (only `argument-nodes/C11.md`; `argument-map.md` untouched; no git writes) stated? [Constraint, Spec §FR-008] (Met: FR-008: only argument-nodes/C11.md; argument-map.md, feature.json and git untouched)
- [x] CHK018 - Is the prohibition on "local or remote is better" and "layer evaluated" wording stated? [Constraint, Spec §FR-009] (Met: FR-009 and quickstart step 4 grep)
- [x] CHK019 - Is the dependency on RP-078..RP-081 being implemented before writing stated? [Dependency, Spec §FR-010] (Met: FR-010: not before proceed and RP-078..RP-081 implemented)

## Notes
- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
