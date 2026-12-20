# Audit Chain Requirements Quality Checklist: Workspace provider-audit hash chain (MG-1718)

**Purpose**: Unit tests for the requirements of the audit chain: integrity, migration, CLI output contract, test evidence
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the exact fields covered by the chain value listed, including which fields are excluded (seq, link fields)? [Completeness, Spec §FR-001, Contract]
- [x] CHK002 Is the value used for the first chained row (no predecessor) defined? [Completeness, Spec §FR-001]
- [x] CHK003 Are requirements for the link value (when it is written and what it covers) specified? [Completeness, Spec §FR-002]
- [x] CHK004 Is the schema change stated as additive, with the treatment of rows written before it? [Completeness, Spec §FR-004]
- [x] CHK005 Is the behaviour of a failed migration (partial upgrade) defined? [Gap, Recovery]

## Requirement Clarity

- [x] CHK006 Is "broken" defined by an explicit list of conditions rather than a vague "tampered"? [Clarity, Spec §FR-006]
- [x] CHK007 Is the hashed text form defined unambiguously (field order, separators, null marker)? [Clarity, Contract]
- [x] CHK008 Is the exit code of a broken chain named concretely? [Clarity, Spec §FR-007]
- [x] CHK009 Are the JSON field names and their presence rules (brokenAt and reason only when broken) specified? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK010 Are the unchained-row rules consistent between User Story 3, the Clarifications and FR-006? [Consistency]
- [x] CHK011 Do the reason codes in the data model match the conditions of FR-006? [Consistency, Data model]
- [x] CHK012 Is the read-only rule of validate (FR-009) consistent with the existing validate behaviour? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Does the ledger AC-1 map to a named test with both an intact and an edited case? [Traceability, Spec §SC-004]
- [x] CHK014 Is a planted negative (a check that ignores the chain) required so the test can fail? [Measurability, Spec §SC-004]
- [x] CHK015 Is "any one field of any one row" bounded to a concrete set of planted cases? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK016 Are deletion, swap, last-row edit and malformed value cases covered? [Coverage, Edge Cases]
- [x] CHK017 Is the empty audit table case defined? [Edge Case]
- [x] CHK018 Are concurrent appends addressed? [Coverage, Clarifications]
- [x] CHK019 Are backups, archives and restore addressed? [Coverage, Clarifications]

## Security and Privacy

- [x] CHK020 Is it stated that no prompt, response, transcript or credential enters the hashed text? [Security, Spec §Assumptions, FR-003]
- [x] CHK021 Is the limit of the guarantee (tamper-evident, not a signature) documented? [Assumption]

## Dependencies and Assumptions

- [x] CHK022 Is the no-new-dependency constraint and the Qt-free core placement stated? [Dependency, Spec §FR-010, Plan]
- [x] CHK023 Is the out-of-scope CAP-0262 row 2 stated explicitly? [Scope]
