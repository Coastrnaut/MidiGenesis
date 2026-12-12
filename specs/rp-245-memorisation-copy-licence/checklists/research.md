# Research-quality Checklist: RP-245 memorisation, copy screening and licence analysis

**Purpose**: Unit tests for the requirements of a doc-only RP analysis (evidence, scope, owner boundary, hard rules)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement written well enough; it does not mean the analysis is done.
Evaluated by the research agent on the reviewer's request (brief: tick before analyze, fix the spec or plan for any
unmet item).

## Requirement Completeness

- [x] CHK001 Does the spec name every child in scope and the count of findings in each? [Completeness, Spec §SC-001]
- [x] CHK002 Is each child's acceptance line tied to a requirement that reports met / not met per part? [Completeness, Spec §FR-001a, §FR-011]
- [x] CHK003 Are the output files and their location (on or off main) specified? [Completeness, Spec §FR-009, §FR-010]
- [x] CHK004 Is the recorded-run evidence for the copy-screen miss rate named (run folder and file)? [Completeness, Plan research D2]

## Requirement Clarity

- [x] CHK005 Are the four outcome values defined with what evidence each needs? [Clarity, Spec §FR-002..FR-004]
- [x] CHK006 Is the row key format defined unambiguously? [Clarity, Spec §Clarifications, data-model]
- [x] CHK007 Is the E04 counting rule, including cases with no result, stated? [Clarity, Spec §FR-005]
- [x] CHK008 Is "owner question" bounded (download, new sample, spend) so research never answers one? [Clarity, Spec §FR-004, Plan D3]

## Requirement Consistency

- [x] CHK009 Do the spec's sources (main for code, research branch for paper text) agree with the plan? [Consistency, Plan D1, Spec §Assumptions]
- [x] CHK010 Is the child-status rule the same in the spec, data model and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Are success criteria countable (16 findings, 4 statuses, 5-25 rules, under 8 KB)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 Can every hard rule be checked as a zero count? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the case of lost source material (the 137 X8 sequences) addressed? [Edge Case, Spec §Edge Cases, §FR-006]
- [x] CHK014 Is the case of a recorded result contradicting paper text addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is the case of a Codex-wave source addressed without opening forbidden files? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is a defect found by reading a research-owned rule given a disposition? [Coverage, Plan D3]

## Non-Functional: privacy, licence, safety

- [x] CHK017 Are holdout paths, forbidden files and the no-download rule stated as requirements? [Coverage, Spec §FR-012, Plan Constraints]
- [x] CHK018 Is the limit on quoting sources (no more than 15 words) stated for the rules file? [Gap, contracts]

## Dependencies and Assumptions

- [x] CHK019 Is the assumption that the corpus approval covers only the study brief check stated, with its source? [Assumption, Spec §Assumptions]
- [x] CHK020 Is the mapping from the ledger's short source ids to readable paths stated? [Assumption, Spec §Assumptions]
