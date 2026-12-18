# Review Checklist: Interface index with unsupported list (MG-3694)

**Purpose**: Requirements quality for the index contents, the check's defects, owner derivation, the unsupported
listing and the offline/Qt-free constraints
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all ten interface kinds of AC-1 named with the registry each comes from? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 - Are the fields of every row (owner, spec path, owner source, support, reason) specified? [Completeness, Spec §FR-004]
- [x] CHK003 - Are all defect kinds of the check enumerated with their output lines? [Completeness, Spec §FR-007]
- [x] CHK004 - Is the write mode's behaviour (rewrite, then check) specified? [Completeness, Spec §FR-008]
- [x] CHK005 - Are the planted self-test cases listed so each defect has a negative control? [Completeness, Spec §FR-009, §SC-002]
- [x] CHK006 - Is the ownership map's content and its own validity rule (every entry names a registered interface) defined? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 - Is "names the interface in a code span" defined precisely (equal or name-plus-space prefix, program prefixes)? [Clarity, Clarifications]
- [x] CHK008 - Are "supported", "read-only" and "unsupported" defined? [Clarity, Assumptions]
- [x] CHK009 - Is the owner resolution order unambiguous per kind? [Clarity, Spec §FR-005]
- [x] CHK010 - Is the schema id form (quoted `mg.<name>/<n>` in src/ and include/) stated exactly? [Clarity, Spec §FR-002]
- [x] CHK011 - Is the row order of the generated file specified to the byte? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK012 - Are the kinds consistent between FR-003, the data model and the contract? [Consistency]
- [x] CHK013 - Is the output path the same in the spec, plan, contract and quickstart? [Consistency]
- [x] CHK014 - Does the mcp-route naming in the clarifications agree with User Story 3? [Consistency]

## Acceptance Criteria Quality

- [x] CHK015 - Can SC-001 (every interface exactly once with a ledger owner) be checked mechanically? [Measurability, Spec §SC-001]
- [x] CHK016 - Is the performance target quantified? [Measurability, Spec §SC-002, Clarifications]
- [x] CHK017 - Is the docs-cap outcome measurable (count unchanged)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are duplicate names across files and across kinds addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the behaviour for a missing or invalid committed index defined? [Edge Case]
- [x] CHK020 - Is the behaviour for an owner missing from the ledger defined? [Exception Flow, Spec §Edge Cases]
- [x] CHK021 - Is a new matcher mode added to the registry covered by the missing-row rule? [Coverage, Clarifications]
- [x] CHK022 - Is the effect of later spec-folder retirement on derived owners addressed? [Edge Case]

## Non-Functional, Privacy and Constraints

- [x] CHK023 - Are offline operation, no Qt and no private-data reads stated? [Non-Functional, Spec §FR-010]
- [x] CHK024 - Is the holdout exclusion stated for every file walk? [Privacy, Spec §FR-010]
- [x] CHK025 - Is "no gate.cmake change" stated, and the gate list placement given? [Constraint, Clarifications]

## Dependencies and Assumptions

- [x] CHK026 - Is the reliance on other checks keeping the audit and parity map current stated as an assumption? [Assumption]
- [x] CHK027 - Is the exclusion of Python-only schemas stated with its reason? [Assumption]

## Notes

- All 27 items reviewed against spec.md, plan.md, data-model.md and contracts/interface-index.md on 2026-12-18; FR-001
  (row order) and FR-010 (holdout, input errors) were tightened during the review.
