# Analysis Record Checklist: RP-242 tool grounding (children RP-340, RP-341, RP-342)

**Purpose**: Requirements-quality check of the research analysis record before analyze and implement
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met. Under the analysis brief the record's
author acts as reviewer and ticks only items that are really met, after fixing the spec or plan for the rest.

## Requirement Completeness

- [x] CHK001 - Is every findings row assigned to exactly one child or to the "dropped by the split" group? [Completeness, Spec §Scope after the split, Plan §Child mapping]
- [x] CHK002 - Are the four outcome values and the evidence each one needs defined? [Completeness, Spec §FR-002..FR-005]
- [x] CHK003 - Are all deliverables named with their exact paths, including which go to main and which stay off main? [Completeness, Spec §FR-001, §FR-011]
- [x] CHK004 - Is the per-child report against each acceptance line required? [Completeness, Spec §FR-013]
- [x] CHK005 - Is the trace-coding plan required for RP-342's acceptance (two labellers, agreement, cause check, replay)? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK006 - Is "cell ended ok" defined as a process fact, not a quality result? [Clarity, Spec §Terms]
- [x] CHK007 - Is the line between `reopened` and `closed` stated (current versus archived text)? [Clarity, Spec §Clarifications, §FR-003]
- [x] CHK008 - Is it stated when a row is `proposed` rather than closed under an existing MG id? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the outcome rule for rows dropped by the split stated? [Clarity, Spec §Scope after the split]

## Requirement Consistency

- [x] CHK010 - Do the output paths agree across spec, plan, data model and quickstart? [Consistency, Spec §FR-001, Plan §Project Structure]
- [x] CHK011 - Is the ledger-status rule consistent (research proposes, the coordinator records, no ledger edit)? [Consistency, Spec §Scope after the split, §FR-009]

## Acceptance Criteria Quality

- [x] CHK012 - Can row coverage be measured objectively (40 of 40, same keys, same order)? [Measurability, Spec §SC-001, Quickstart step 1]
- [x] CHK013 - Is the rules file's format measurable (5-25 rules, Why and From, under 8 KB)? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are forbidden-source rows (Codex wave tables) covered with a judging rule? [Edge Case, Spec §Clarifications]
- [x] CHK015 - Is a count that would need a product binary covered ("not computed")? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are copied or mirrored run folders kept from being counted twice? [Edge Case, Gap -> Research §D1 copies note; Spec §FR-006 "never pooled"]

## Non-Functional (safety and provenance)

- [x] CHK017 - Are holdout and forbidden-file rules stated as requirements with a measurable criterion? [Security, Spec §FR-010, §SC-004]
- [x] CHK018 - Are no-build, no-spend, no-network and no-sub-agent limits stated? [Constraint, Spec §FR-009]
- [x] CHK019 - Must counts be labelled unregistered and descriptive and never pooled? [Honesty, Spec §FR-006, Constitution VI]

## Dependencies and Assumptions

- [x] CHK020 - Is the dependency on read-only recorded results outside the repo stated? [Assumption, Spec §Assumptions]

## Notes

- CHK006, CHK009 were met only after the spec fixes in the same commit (term "cell ended ok"; rule for dropped rows).
- CHK001 was met after adding Plan §Child mapping.
