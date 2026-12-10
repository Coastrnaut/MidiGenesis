# Money-safety Requirements Checklist: Share cap, durable reserve, no resend, deadlines, truncation

**Purpose**: Unit tests for the requirements of MG-1079
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all limits a reservation is checked against enumerated (allowance, share, combined, key)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "durable" defined (written and flushed before the send)? [Clarity, Spec §FR-001]
- [x] CHK003 - Are the refusal codes for every limit named? [Completeness, Spec §FR-001, §FR-004, §FR-008, §FR-010]
- [x] CHK004 - Are every field and validation rule of the budget profile defined? [Completeness, Spec §FR-009, data-model.md]
- [x] CHK005 - Is the content of a share opening entry defined (who, quote, time, which profile)? [Completeness, Spec §FR-010, data-model.md]
- [x] CHK006 - Are the stages covered by truncation handling named (album bible and every other stage)? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK007 - Are "cumulative cap" and "per-run allowance" each defined with what they count? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the amount format (decimal string, at most six fraction digits, integer micro-USD) stated for every input amount? [Clarity, Spec §FR-006, §FR-009]
- [x] CHK009 - Are request deadline and campaign end defined, including the default end without a profile? [Clarity, Spec §FR-008, §US4-3]
- [x] CHK010 - Is "byte-identical" bounded (which outputs, compared against which build)? [Clarity, Spec §SC-005]

## Requirement Consistency

- [x] CHK011 - Do FR-005 and US5-1 agree on when the limit report appears? [Consistency, Spec §FR-005, §US5]
- [x] CHK012 - Is the retry path in US3-3 consistent with FR-007 and the Clarifications (resolve with acknowledgement)? [Consistency]
- [x] CHK013 - Does the test list of FR-013 match the SC counts (17 cases, SC-006)? [Consistency, Spec §FR-013, §SC-006]
- [x] CHK014 - Are the new `budget.*` codes consistent with the existing `keyring.*` codes (which applies where)? [Consistency, plan.md Summary 2]

## Acceptance Criteria Quality

- [x] CHK015 - Are R8F39-AC02, AC03 and AC05 each mapped to a measurable success criterion? [Acceptance Criteria, Spec §SC-001..003]
- [x] CHK016 - Is the concurrency criterion measurable with a trial count? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK017 - Is crash recovery between reservation and send covered? [Recovery, Spec §US1-3, §FR-003]
- [x] CHK018 - Is an allowance larger than the share room addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is an unreadable clock addressed? [Exception Flow, Spec §Edge Cases]
- [x] CHK020 - Is a truncated reply that still parses addressed? [Edge Case, Spec §US6-2]
- [x] CHK021 - Are malformed profiles (unknown field, duplicate key, sum over combined) addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional (Security, Privacy, Performance)

- [x] CHK022 - Is it stated that a file (study or run) can never raise an owner-only cap or open an owner-only share? [Security, Spec §FR-010]
- [x] CHK023 - Is it stated where the owner quote is kept and that it never enters wire logs? [Privacy, Gap]
- [x] CHK024 - Is a performance bound for the reservation check stated? [Performance, plan.md Technical Context]
- [x] CHK025 - Is it stated that tests never touch the real ledgers, keys, credentials or network? [Security, Spec §SC-006, §Assumptions]

## Dependencies and Assumptions

- [x] CHK026 - Is the dependency on MG-1078 (spy, pin, decimal parser) stated? [Dependency, Spec §Input, plan.md]
- [x] CHK027 - Is the size and the possible rule-7 split recorded? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-10 (agent, before analyze): 27/27 met after fixes: CHK010 SC-005 bounded (files compared, masking,
  branch base build); CHK014 FR-011a separates `budget.*` from `keyring.*`; CHK023 owner quote only in the ledger entry
  (FR-010); CHK024 SC-007 reservation-check bound; CHK026 MG-1078 decimal parser named in the Input.

- `/speckit-implement` reads checklist state but does not modify markers.
