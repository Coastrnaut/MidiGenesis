# Build Requirements Quality Checklist: Metric documentation cards

**Purpose**: Merge-gate review of the MG-733 requirements (completeness incl. negative cases, clarity, consistency,
exit codes, traceability, constraints)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Are all card fields (definition, validity record, relation declarations, result fields) listed? [Completeness, Spec §FR-002]
- [x] CHK002 Are the verdict words for every result field enumerated? [Completeness, Spec §FR-003]
- [x] CHK003 Is the citation defined with all three parts (path, file sha256, entry hash)? [Completeness, Spec §FR-004]
- [x] CHK004 Is the result-file shape (schema name, entry hash, per-metric fields) specified? [Completeness, contracts/metric-cards.md]
- [x] CHK005 Is the Markdown output (one page per metric, index, folder) specified? [Completeness, Spec §FR-007/FR-008]
- [x] CHK006 Are the evidence records of the named tests named? [Completeness, Spec §FR-010]

## Negative cases and exit codes

- [x] CHK007 Is every refusal of a result file listed with its exit code (missing entry hash, bad verdict, unregistered metric, repeat, second source, bad interval, not JSON)? [Coverage, Spec §FR-004, Edge Cases]
- [x] CHK008 Is an unreadable result file given an exit code distinct from a malformed one? [Gap, Plan A3]
- [x] CHK009 Is a results path that is absolute or leaves the working folder covered? [Gap, Plan A1]
- [x] CHK010 Are the Markdown refusals (missing folder 3, existing page 7, without --all 2) specified, including that a refusal writes nothing? [Coverage, Spec §FR-007, US3-3]
- [x] CHK011 Is a redundancy partner that is not registered covered? [Edge Case, data-model.md]
- [x] CHK012 Do the exit codes match the studio exit table (2 usage, 3 io, 5 validation, 7 refused)? [Consistency, contracts/metric-cards.md]

## Requirement Clarity

- [x] CHK013 Is "quality reading" defined by a concrete word list and its allowed negations? [Clarity, Spec §FR-005, Plan A5]
- [x] CHK014 Is "relative to the repository" for the citation path made precise? [Clarity, Spec §FR-004, Plan A1]
- [x] CHK015 Is how several result files are given on the command line stated? [Clarity, Spec Clarifications, Plan A2]
- [x] CHK016 Is the page file naming stated? [Clarity, Plan A4]

## Requirement Consistency

- [x] CHK017 Do the Clarifications (no second command, JSON plus Markdown, offline) agree with FR-001, FR-007 and FR-009? [Consistency]
- [x] CHK018 Does the schema statement (v1 with fields added) agree between the spec Assumptions and the plan? [Consistency]
- [x] CHK019 Is "a verdict in a result file is never untested" consistent with FR-003's untested as absence? [Consistency, contracts]

## Acceptance Criteria and traceability

- [x] CHK020 Is each success criterion measurable (counts 100%, 0, byte-identical)? [Measurability, Spec §SC-001..004]
- [x] CHK021 Does each user story map to a named test (core.r6_metric_cards, cli.r6_metric_cards_results)? [Traceability, Spec §FR-010]
- [x] CHK022 Is the determinism requirement (byte-identical) stated for both JSON and Markdown? [Coverage, Spec §SC-004]

## Constraints

- [x] CHK023 Are Qt-free core, offline, 0 USD and no personal paths stated? [Constraint, Spec §FR-009]
- [x] CHK024 Is the dependency on MG-730's command and MG-807's later results stated? [Dependency, Spec Assumptions]

## Review (2026-12-06, feature agent)

24/24 met after spec fixes: CHK008/CHK009/CHK011 and the `untested`-in-file case added to Edge Cases (exit 3 unreadable,
exit 2 absolute or `..` path, exit 5 bad partner); CHK013 word list and negations written into FR-005; CHK014 citation
path made precise in FR-004; CHK015 comma-separated files in FR-001; CHK016 page names in FR-007; CHK010 "writes
nothing" added to FR-007.
