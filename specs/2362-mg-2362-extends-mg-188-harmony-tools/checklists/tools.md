# Harmony Tool Requirements Checklist: MG-2362

**Purpose**: Unit tests for the requirements of the cadence rows, preview and MCP contract
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [x] CHK001 - Are all row fields named with their allowed values? [Completeness, Spec §FR-001..002, data-model]
- [x] CHK002 - Is the set of sections a revision touches defined? [Completeness, Clarifications]
- [x] CHK003 - Are the readings for planned and ensemble cadence each defined, including their source score? [Completeness, Clarifications]
- [x] CHK004 - Is the mapping between ensemble subtypes and planned cadence names stated for `agrees`? [Completeness, Clarifications]

## Clarity and Consistency

- [x] CHK005 - Is "notes unchanged" defined precisely? [Clarity, Clarifications]
- [x] CHK006 - Is the goal reading with `AT bar` defined? [Clarity, US2 scenario 4]
- [x] CHK007 - Do the spec and the contract agree on which output fields are present in a preview? [Consistency, Spec §FR-003, Contract]
- [x] CHK008 - Is the "diagnose output" surface interpretation stated and consistent with the existing command table? [Assumption, research]

## Coverage and Compatibility

- [x] CHK009 - Are refusals (locked bar, unknown harmony) required to stay unchanged and to precede any preview? [Coverage, Edge Cases, Spec §FR-004]
- [x] CHK010 - Are no-goal, silent-end and fewer-than-two-chords cases covered? [Coverage, US1/US2, Clarifications]
- [x] CHK011 - Is the row cap and truncation behaviour specified? [Edge Case]
- [x] CHK012 - Is it stated that existing output fields stay and stored candidates replay unchanged? [Compatibility, Spec §FR-004, Edge Cases]
- [x] CHK013 - Is the "preview writes nothing" rule stated with an observable check (no candidate id, workspace unchanged)? [Measurability, US2 scenario 2]

## Rules and Acceptance

- [x] CHK014 - Are the no-metric, no-registry-row and no-CHART-input rules and the descriptive wording stated? [Dependency, Spec §FR-005]
- [x] CHK015 - Does each AC have a planted project with exact expected values? [Measurability, US1, US2]
- [x] CHK016 - Is the frozen MG-753 checker named as untouched? [Dependency, Background]
