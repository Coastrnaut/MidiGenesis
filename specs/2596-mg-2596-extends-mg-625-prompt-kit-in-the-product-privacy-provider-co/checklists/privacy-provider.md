# Privacy-provider Requirements Checklist: MG-2596

**Purpose**: Requirements quality for the reasoning verdict in the call record
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are the three verdict values and the "no verdict" case all defined? [Completeness, Spec §FR-001, §Key Entities]
- [ ] CHK002 Is the rule for each setting (off; low/medium/high) and each report state given? [Completeness, Spec §US1]
- [ ] CHK003 Is the failed-after-handover case defined? [Completeness, Spec §Edge Cases]
- [ ] CHK004 Is the refused-before-sending case defined? [Completeness, Spec §Edge Cases, §Clarifications]
- [ ] CHK005 Is the reading of older audits defined? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK006 Is "carried a reasoning setting" tied to what was handed over, not only requested? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the reason an effort level is never "ignored" stated? [Clarity, Spec §US1/AC4]

## Requirement Consistency

- [ ] CHK008 Do FR-001 (local-compatible only) and US1/AC5 (Claude and mocks get none) agree? [Consistency]
- [ ] CHK009 Is the audit export's scope consistent between Clarifications and FR-001? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..003 countable? [Measurability, Spec §SC]
- [ ] CHK011 Is the planted fault named with its expected outcome? [Measurability, Spec §FR-005]

## Privacy and Non-Functional

- [ ] CHK012 Is it stated that no extra request is sent and no reasoning text is read? [Privacy, Spec §FR-002]
- [ ] CHK013 Is it stated that mocks never get a verdict (mocks never count as real models)? [Constitution, Spec §US1/AC5]
- [ ] CHK014 Is the field's content bounded to fixed words (no free text from the server)? [Privacy, data-model.md]
- [ ] CHK015 Is the documentation of recorded fields named as changing? [Completeness, Spec §FR-004]

## Dependencies and Scope

- [ ] CHK016 Are AC-2..AC-4 marked covered with their sources? [Scope, Spec §Assumptions]
- [ ] CHK017 Is the local adapter (address handling) excluded from change? [Scope, Spec §Assumptions]
- [ ] CHK018 Is the studio display named as a split? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist but does not change its markers.
