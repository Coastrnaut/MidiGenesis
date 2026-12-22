# Privacy-provider Requirements Checklist: MG-2596

**Purpose**: Requirements quality for the reasoning verdict in the call record
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the three verdict values and the "no verdict" case all defined? [Completeness, Spec §FR-001, §Key Entities]
- [x] CHK002 Is the rule for each setting (off; low/medium/high) and each report state given? [Completeness, Spec §US1]
- [x] CHK003 Is the failed-after-handover case defined? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is the refused-before-sending case defined? [Completeness, Spec §Edge Cases, §Clarifications]
- [x] CHK005 Is the reading of older audits defined? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK006 Is "carried a reasoning setting" tied to what was handed over, not only requested? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the reason an effort level is never "ignored" stated? [Clarity, Spec §US1/AC4]

## Requirement Consistency

- [x] CHK008 Do FR-001 (local-compatible only) and US1/AC5 (Claude and mocks get none) agree? [Consistency]
- [x] CHK009 Is the audit export's scope consistent between Clarifications and FR-001? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..003 countable? [Measurability, Spec §SC]
- [x] CHK011 Is the planted fault named with its expected outcome? [Measurability, Spec §FR-005]

## Privacy and Non-Functional

- [x] CHK012 Is it stated that no extra request is sent and no reasoning text is read? [Privacy, Spec §FR-002]
- [x] CHK013 Is it stated that mocks never get a verdict (mocks never count as real models)? [Constitution, Spec §US1/AC5]
- [x] CHK014 Is the field's content bounded to fixed words (no free text from the server)? [Privacy, data-model.md]
- [x] CHK015 Is the documentation of recorded fields named as changing? [Completeness, Spec §FR-004]

## Dependencies and Scope

- [x] CHK016 Are AC-2..AC-4 marked covered with their sources? [Scope, Spec §Assumptions]
- [x] CHK017 Is the local adapter (address handling) excluded from change? [Scope, Spec §Assumptions]
- [x] CHK018 Is the studio display named as a split? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist but does not change its markers.

## Review notes (2026-12-22, per item)

- CHK001: FR-001 and Key Entities (honoured, ignored, unknown; no field otherwise).
- CHK002: US1 AC1-4 (off; low, medium, high; breakdown or none).
- CHK003: Edge Cases (failed after handover: unknown unless a breakdown is reported).
- CHK004: Edge Cases and Clarifications Q2 (refused before sending: no verdict).
- CHK005: FR-003 and Edge Cases (older audits read with no verdict).
- CHK006: Clarifications Q2 and FR-001 (the effort the transport was handed).
- CHK007: US1/AC4 (token counts cannot show which level was applied).
- CHK008: FR-001 (local-compatible only) and US1/AC5 (Claude and mocks get none) agree.
- CHK009: Clarifications Q1 and FR-001 both keep the export unchanged.
- CHK010: SC-001..003 are counts.
- CHK011: FR-005 (record without a verdict for a call that sent off; caught).
- CHK012: FR-002 (no extra request, no reasoning text) and Edge Cases.
- CHK013: US1/AC5 (mocks carry no verdict).
- CHK014: data-model.md (the field holds one of three fixed words; nothing from the server's text).
- CHK015: FR-004 (documented optional fields name effort_accepted).
- CHK016: Assumptions (AC-2..4 with R-IDEA-31343, R-IDEA-6614, R-IDEA-7797).
- CHK017: Assumptions (the local adapter, address handling owned by MG-3906, is not changed).
- CHK018: Assumptions (studio display is a split).
