# Build Requirements Quality Checklist: Metric validity surfaces

**Purpose**: Merge-gate review of requirement quality for MG-730 (R6-199), build domain
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Does every user story have Given/When/Then scenarios, including negative cases for the command? [Completeness, Spec §US1-3]
- [x] CHK002 Is the exact card text format specified, including how empty or period-ending fields are rendered? [Completeness, Spec §FR-001, data-model]
- [x] CHK003 Are all fields of the card document and of the `--all` document listed with their schema names? [Completeness, Spec §FR-002, contracts]
- [x] CHK004 Is every surface that prints a metric value named, and the out-of-scope ones stated? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 Is "identical text" defined as byte equality of the one card text across surfaces? [Clarity, Spec §SC-002]
- [x] CHK006 Is the reference the tests compare against (registry export) named precisely? [Clarity, Spec §Assumptions, research R5]
- [x] CHK007 Is "omits the status" decidable (status required in each surface's schema or text)? [Clarity, Spec §FR-005, FR-006]

## Requirement Consistency

- [x] CHK008 Do the command location and name agree between the clarification, FR-007, the plan and the successor's expected handler file? [Consistency, Spec §Clarifications, Plan §Design]
- [x] CHK009 Do the test names agree across spec, plan, quickstart and the prompt? [Consistency, Spec §SC-005]
- [x] CHK010 Is the MCP file divergence from the prompt recorded as a decision? [Consistency, Plan §MCP]

## Error and Exit-Code Semantics

- [x] CHK011 Are error codes mapped onto the existing R6-061 exit classes (usage 2, validation 5) without a new class? [Error semantics, Spec §FR-003]
- [x] CHK012 Is it stated that no card is printed on error? [Error semantics, Spec §US1-3]

## Traceability

- [x] CHK013 Does every acceptance scenario map to a named test and an evidence file? [Traceability, Plan §Tests]
- [x] CHK014 Is a planted surface defect required so the tests are shown to detect a mismatch? [Measurability, Spec §SC-004]

## Constraints

- [x] CHK015 Are Qt-free core/CLI/MCP, offline, 0 USD and no-credentials constraints stated? [Constraints, Spec §FR-008]
- [x] CHK016 Is the MCP result size bound addressed for unclipped card text? [Non-Functional, Plan §Technical Context, research R3]
- [x] CHK017 Are the regenerated pinned artefacts (analyze-seeds golden, MCP goldens, command catalog) listed? [Dependency, Plan §Project Structure]

## Notes

- Generated unticked; evaluated in step S4.1.
