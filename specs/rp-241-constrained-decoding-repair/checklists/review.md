# Research Record Review Checklist: RP-241 (children RP-336..339)

**Purpose**: Unit tests for the requirements of this research record: evidence traceability, child mapping, hard-rule
compliance and outcome definitions.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Does the spec name all four children with their acceptance lines copied from the ledger? [Completeness, Spec §Scope after the split]
- [ ] CHK002 - Does the spec say what happens to rows the split dropped? [Completeness, Spec §Scope after the split]
- [ ] CHK003 - Are all three outputs (outcomes file, rules file, status.md) named with exact paths? [Completeness, Spec §FR-001, FR-007, FR-011]
- [ ] CHK004 - Is the converge report's per-child verdict required, with the proposed status? [Completeness, Spec §FR-013]

## Requirement Clarity

- [ ] CHK005 - Are the four outcome words defined, each with what its evidence must contain? [Clarity, Spec §FR-002..FR-006]
- [ ] CHK006 - Is "the named analysis is done" defined when no new run is made? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "equal cost" defined? [Clarity, Spec §Terms]
- [ ] CHK008 - Is the choice between `owner` and `proposed` for an unrun comparison stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 - Is the edit scope in FR-009 consistent with the output paths in FR-001 and FR-011? [Consistency, Spec §FR-009]
- [ ] CHK010 - Do the plan's output paths match the spec's? [Consistency, Plan §Project Structure]
- [ ] CHK011 - Is the rule that research never edits the ledger stated in both spec and plan? [Consistency, Spec §Scope after the split, Plan §Constraints]

## Acceptance Criteria Quality

- [ ] CHK012 - Are the success criteria countable (43 of 43, 100%, exact count match, rules size)? [Measurability, Spec §SC-001..SC-006]
- [ ] CHK013 - Is each child's verdict scale (met, partly met, open) defined? [Measurability, Data model §Child status]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are moved files, missing blobs and cut-off summaries covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the handling of rows whose source is a never-open table (codex-wave) specified? [Coverage, Spec §Clarifications]
- [ ] CHK016 - Is the handling of not-estimable recorded results stated (no implied effect)? [Coverage, Plan §Constitution Check VI]

## Non-Functional (rules and safety)

- [ ] CHK017 - Are the holdout and never-open paths listed as prohibitions? [Security, Spec §FR-008, Plan §Constraints]
- [ ] CHK018 - Are builds, tests, tokens, paid and network calls excluded? [Spec §FR-008, Plan §Constraints]
- [ ] CHK019 - Is the no-attribution rule and the commit cadence stated? [Spec §FR-010]
- [ ] CHK020 - Is the 15-word quote limit stated for the rules file? [Spec §FR-011]

## Dependencies and Assumptions

- [ ] CHK021 - Are the recorded-result sources (RC1 offline E*-r2) and their read-only status documented? [Assumption, Plan §Technical Context]
- [ ] CHK022 - Is the assumption that the findings table on this branch is current recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
