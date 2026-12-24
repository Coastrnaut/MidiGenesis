# Provider Notice Checklist: MG-4128

**Purpose**: Unit tests for the requirements of the recorded-provider notice
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement written well; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it stated which recorded choice is read on opening (which branch)? [Completeness, Spec §FR-001, Clarifications] (met: Clarifications Q1 and FR-001: the branch the studio shows; main on the command line) (reader ae11, 2026-12-23: right)
- [x] CHK002 Are the four parts of the notice (kind, address, model, identifier) and the action named? [Completeness, Spec §FR-002] (met: FR-002 names kind, address, model, identifier and the action) (reader ae11, 2026-12-23: right)
- [x] CHK003 Are all three places named (studio open, studio import, command line info and restore)? [Completeness, Spec §FR-002, FR-005, FR-006] (met: FR-002, FR-005, FR-006) (reader ae11, 2026-12-23: right)
- [x] CHK004 Is the damaged choice required in every place, with its code and without its text? [Completeness, Spec §FR-007] (met: FR-007 (code, action, never the stored text) and Clarifications Q3) (reader ae11, 2026-12-23: right)
- [x] CHK005 Is it required that the notice stays with the window's song? [Completeness, Spec §FR-009] (reader W 2026-12-23: the old question asked for the removal FR-009 no longer requires; FR-009 now requires the notice to stay; for the reader) -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md) (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK006 Is "set up here" defined? [Clarity, Spec §Assumptions] (met: Assumptions: the studio's provider profiles contain the identifier) (reader ae11, 2026-12-23: right)
- [x] CHK007 Is what the command line can and cannot say stated without a guess? [Clarity, Spec §FR-006, Edge Cases] (met: FR-006 and Edge Cases: names the recorded provider; the studio checks) (reader ae11, 2026-12-23: right)
- [x] CHK008 Is "key-like text" scoped to the fields it covers (kind, id, origin), as AC-5 says? [Clarity, Spec §FR-008] (met: fixed: FR-008 now names kind, id and origin) (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK009 Do SC-001 and FR-006 agree on what the command line says? [Consistency, Spec §SC-001, FR-006] (met: fixed: SC-001 now says what each place says) (reader ae11, 2026-12-23: right)
- [x] CHK010 Does the action wording reuse the existing missing-profile wording, so there is one wording? [Consistency, Spec §Assumptions] (met: Assumptions: reuses the MG-483 wording) (reader ae11, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..005 counted (3 of 3 places, 0 connections, 0 refusals with planted text)? [Measurability, Spec §SC-001..005] (met: SC-001..005 counted) (reader ae11, 2026-12-23: right)
- [x] CHK012 Are both planted faults (choice not read; raw kind text) named? [Acceptance Criteria, Spec §SC-005, US1 scenario 4] (met: SC-005 and US1 scenario 4 / US3 scenario 2) (reader ae11, 2026-12-23: right)

## Privacy and Non-Functional

- [x] CHK013 Is "nothing contacted, nothing switched, no setting changed" a requirement with a measure? [Security, Spec §FR-004, SC-002] (met: FR-004 with SC-002 (0 connections, 0 setting changes)) (reader ae11, 2026-12-23: right)
- [x] CHK014 Is it stated that tests use made-up providers and no real key? [Security, Spec §Assumptions] (met: Assumptions: made-up providers, made-up key-like string only) (reader ae11, 2026-12-23: right)
- [x] CHK015 Is it required that a notice names only fields of a valid reference? [Security, Spec §FR-008] (met: FR-008 second clause) (reader ae11, 2026-12-23: right)

## Scenario and Edge Case Coverage

- [x] CHK016 Are no choice, offline, legacy project and another song opened covered? [Edge Case, Spec §Edge Cases] (met: Edge Cases list all four) (reader ae11, 2026-12-23: right)
- [x] CHK017 Is the song required to open in every case (missing, damaged)? [Coverage, Spec §FR-003, US3 scenario 1] (met: FR-003 and US3 scenario 1) (reader ae11, 2026-12-23: right)
- [x] CHK018 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (docs/cli/README.md (info, restore) and docs/guides/ai-composer.md; both change) -> the older text of this box was wrong on reader OO at 28d6e2f7de; repaired, open for a second look (reader ae11, 2026-12-23: right)
