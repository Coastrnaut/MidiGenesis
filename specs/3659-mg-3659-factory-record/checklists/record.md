# Requirements Quality Checklist: Song factory per-song record (MG-3659)

**Purpose**: Unit tests for the requirements of the header, event log, states, digests, secrets and checker
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all header fields listed, including seed, sheet parts, placement, tools, key label or auth mode, purpose, mock, build identity, run id and cell? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK002 Are the route-specific header fields (CLI and API) defined? [Completeness, Spec §Clarifications]
- [x] CHK003 Is every event kind named with the data it must carry? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK004 Are all ledger AC-1 items placed (usage, cost, tokens, turns, rc in result; first vs repair in attempts; trace hash in the trace step; arm label in the header)? [Completeness, Spec §FR-002, §FR-004, §FR-005]
- [x] CHK005 Is the failure digest defined for every non-ok outcome? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 Is "write-once" defined with its refusal code and the guarantee that the first bytes stay? [Clarity, Spec §FR-002, §SC-003]
- [x] CHK007 Is the chain rule exact (seq from 1, prev of event 1 = header sha256, own hash over the rest)? [Clarity, Spec §FR-003]
- [x] CHK008 Is the source of before- and after-hashes defined? [Clarity, Spec §Clarifications]
- [x] CHK009 Is the secret pattern stated precisely, with the sha256 exception? [Clarity, Spec §FR-008, §Clarifications]
- [x] CHK010 Is each derived state defined from the log alone? [Clarity, Spec §FR-006]
- [x] CHK011 Is the time format for UTC and EST fixed? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK012 Does the write-once header agree with the append-only events (no conflict with AC-2)? [Consistency, Spec §FR-001..FR-003]
- [x] CHK013 Do the checker codes in the spec match the CLI contract? [Consistency, Spec §FR-007, contracts/cli.md]
- [x] CHK014 Are attempt kinds consistent between FR-005 and the send data in data-model.md? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK015 Is the crash between send and result covered, with the no-resend rule? [Coverage, Spec §US1, §FR-006]
- [x] CHK016 Are deleted, reordered, edited and cut-off events covered? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK017 Are unrecorded hand edits and unnamed files covered with separate codes? [Coverage, Spec §FR-007]
- [x] CHK018 Is an override without a rule refused? [Coverage, Spec §US2 scenario 5]
- [x] CHK019 Are bad paths (absolute, .., the record's own files) and file deletions covered? [Edge Case, Spec §FR-009, §Edge Cases]
- [x] CHK020 Is a second send while one is open covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK021 Is the study rule (purpose study and mock false) stated for evidence readers? [Non-Functional, Spec §US3, §FR-007]
- [x] CHK022 Are the no-secret, no-network and Qt-free rules stated? [Non-Functional, Spec §FR-008, §FR-011]
- [x] CHK023 Is it stated which features call this module, and that raw text stays out of the portable archive? [Assumption, Spec §Assumptions]
- [x] CHK024 Are exit codes defined for every CLI outcome? [Completeness, Spec §FR-010]
