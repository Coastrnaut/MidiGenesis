# Privacy and Provider Requirements Checklist: MG-2576 One-step Claude connect residual

**Purpose**: Review the quality of the privacy, consent and provider requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 Is it stated that the reopen check sends no request in every case, with a count to measure? [Completeness, Spec §FR-001, §SC-001]
- [ ] CHK002 Is the source of the offer (the kept list, not a new listing) stated? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the outcomes of both answers (accept, decline) to the announcement specified? [Completeness, Spec §US1, §FR-003]
- [ ] CHK004 Is the next AI step's model defined for every reopen state, including the held case and its reason code? [Completeness, Spec §FR-003]
- [ ] CHK005 Is the case with no non-retired Opus in the kept list specified? [Completeness, Spec §US1 AS5]
- [ ] CHK006 Is the consent statement's position in the flow specified for both entry points? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK007 Is the announcement wording fixed exactly, for both the offer and the no-offer case? [Clarity, Clarifications]
- [ ] CHK008 Is "loopback" defined by an exact host list? [Clarity, Spec §FR-005]
- [ ] CHK009 Is "newest Opus" defined by reference to one ordering rule (MG-587's) rather than restated? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK010 Is the pin rule consistent between the Clarifications and the Edge Cases? [Consistency]
- [ ] CHK011 Do the flow step names agree between FR-004, the key entities and the contract? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is the old route defined for settings without a kept list and for a kept list that does not name the saved model? [Coverage, Spec §FR-002]
- [ ] CHK013 Is a remote detected host excluded explicitly? [Coverage, Spec §US2 AS3]
- [ ] CHK014 Is the no-detection case covered (flow without a local offer)? [Coverage, Edge Cases]

## Privacy and Safety

- [ ] CHK015 Is it stated that no key, account or credential text appears in any announcement or output? [Security, Edge Cases]
- [ ] CHK016 Is it stated that a retired model is never replaced without the person's answer (no silent switch)? [Security, Spec §US1]

## Acceptance Criteria Quality

- [ ] CHK017 Does each CTest name a planted reverted decision it must reject? [Measurability, Spec §FR-006, §SC-004]

## Notes

- Items are reviewed after generation and before `/speckit-analyze`.
