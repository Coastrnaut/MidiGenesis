# Build Requirements Quality Checklist: Claims-code alignment: usage text and header comment

**Purpose**: Merge-gate review of the requirement quality of MG-755 (R6-248), build domain set
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Audience: the autonomous feature agent and the lead at merge. Depth: merge gate. Out of scope per preamble P2.

## Requirement Completeness

- [x] CHK001 - Does each of the two mismatches (usage verb list, catalogue comment) have Given/When/Then scenarios including a negative case? [Completeness, Spec §US1, §US2]
- [x] CHK002 - Is the reference list of implemented album verbs defined (which text or behaviour counts as "implemented")? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK003 - Is the required content of the corrected comment (exact count, registry named) fully specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "every album verb the command implements" made measurable (set equality, non-empty, per-verb acceptance)? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK005 - Is "names the metric registry" stated as a concrete, checkable text requirement? [Clarity, Spec §FR-004]
- [x] CHK006 - Are the terms "top-level usage", "album usage", "named metric catalogue" and "metric registry" defined? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK007 - Do the Clarifications (no behaviour change; count read from the comment) agree with FR-005/FR-006 and the plan Assumptions? [Consistency]
- [x] CHK008 - Is the success criterion on the count consistent with the rule that the test reads the number from the comment rather than hard-coding it? [Consistency, Spec §SC-002, §Edge Cases]

## Error and Exit-Code Semantics

- [x] CHK009 - Does the spec state that no exit code, command or option changes (R6-061 table untouched) and which exit code each verb's `--help` must give? [Error semantics, Spec §FR-003, §FR-006]

## Traceability

- [x] CHK010 - Does every acceptance scenario map to one of the two named tests (`cli.r6_ws_album_usage_verbs`, `core.r6_metric_catalog_comment`)? [Traceability]
- [x] CHK011 - Is the evidence file location and content (command, exit code, log sha256, revision) named? [Traceability, Spec §Assumptions]

## Constraints

- [x] CHK012 - Are the Qt-free core, offline default and absence of credentials or personal paths in test output stated? [Constraints, Spec §FR-006]

## Edge Case Coverage

- [x] CHK013 - Are format changes of the usage text and growth of the catalogue addressed so the tests fail loudly rather than pass silently? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
