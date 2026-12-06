# Build Checklist: Machine-applicable fixes for the most frequent MGL diagnostics

**Purpose**: Requirements-quality review (unit tests for the requirements) before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean implemented.

## Requirement Completeness

- [ ] CHK001 Is the exact list of covered codes, and how it was ranked, written down in a spec artifact? [Completeness, Spec §FR-003]
- [ ] CHK002 Are both edit forms (text span and JSON pointer) defined with their fields and units? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the behaviour defined for a diagnostic that has no fixer or no close candidate? [Completeness, Spec §US1-4]
- [ ] CHK004 Are the three output surfaces named precisely enough to test each one? [Completeness, Spec §FR-006]
- [ ] CHK005 Is the refusal behaviour of the apply function (overlap, out of range) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 Is "seeded instance" defined (source, count per code, fixed seeds)? [Clarity, Spec §FR-004]
- [ ] CHK007 Is "no new error" defined as a comparison of error code sets before and after? [Clarity, Spec §US2-1]
- [ ] CHK008 Is the nearest-name rule stated with its distance limit and tie-break? [Clarity, Spec §FR-007]
- [ ] CHK009 Is the byte offset basis (UTF-8 bytes of the exact input, BOM included, half-open) stated? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK010 Do the clarifications and FR-007 state the same nearest-name rule? [Consistency, Spec §Clarifications]
- [ ] CHK011 Is "at most one fix" consistent between the clarification, FR-001 and the JSON contract (array)? [Consistency]
- [ ] CHK012 Do the assumptions about lint findings agree with the covered-code list (no lint code covered)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK013 Is the 95% threshold measured per code, not pooled? [Measurability, Spec §SC-001]
- [ ] CHK014 Is the byte-identical golden for unaffected plans defined per surface? [Measurability, Spec §SC-003]
- [ ] CHK015 Does every user story name its ctest and the evidence log? [Traceability, Plan §Traceability]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are JSON-input plans covered (which codes get pointer fixes)? [Coverage, Spec §Edge Cases]
- [ ] CHK017 Is the case of several diagnostics of one code in one plan covered? [Coverage, Spec §Edge Cases]
- [ ] CHK018 Is the bounded-diagnostics case (`mgl.too_many_diagnostics`) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Is the rule that validation never applies a fix (document unchanged) stated and measurable? [Coverage, Spec §FR-002, §SC-005]

## Non-Functional, Privacy and Constraints

- [ ] CHK020 Are offline-only, zero outbound connections and 0 USD stated? [Non-Functional, Spec §FR-009]
- [ ] CHK021 Is the Qt-free core constraint stated for the fixer? [Constraint, Spec §FR-009]
- [ ] CHK022 Is the additive-only JSON rule (field written only when non-empty) stated for every surface, including the MCP output schema? [Consistency, Spec §FR-005]

## Dependencies and Assumptions

- [ ] CHK023 Are the predecessor artifacts used (MG-739 taxonomy report, MG-735 seeds) named with paths? [Dependency, Plan §Technical Context]
- [ ] CHK024 Are the taxonomy codes left without a fixer listed with the reason? [Assumption, Plan §Known issues]
