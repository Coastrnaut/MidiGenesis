# Safety Checklist: Enter and Escape never spend, delete, stop paid work or give consent

**Purpose**: Judge whether the requirements on consent, spending, deletion, stopping and the list of questions are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the wording of the requirements good enough. It doesn't mean that the work is done.
These boxes are for an outside judge.

## Consent and spending

- [ ] CHK001 Is "harmless answer" defined so that two readers pick the same answer for the same question? [Clarity, Spec Key Entities]
- [ ] CHK002 Are Enter, Escape and the close button all named for every question that can send, spend or give consent? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the three places of the imported-song question and the three places of the consent dialog each covered by a requirement? [Coverage, Spec §US1.1, §US1.4, §FR-008]
- [ ] CHK004 Is the allowed number of requests stated for each answer to each question? [Measurability, Spec §US1, §SC-001, §SC-002]
- [ ] CHK005 Is it stated that consent wording stays as it is, and is new wording listed for the owner? [Consistency, Spec §FR-010, Assumptions]
- [ ] CHK006 Is the state after an undecided "Answer lost" question defined? [Edge Case, Spec §US1.5]

## Deletion and stopping

- [ ] CHK007 Is each deletion that needs a harmless preset named? [Completeness, Spec §FR-002, §FR-003, §FR-005]
- [ ] CHK008 Is it clear why "Remove key" in the AI settings asks nothing, and that this is an assumption the lead can change? [Assumption, Spec Assumptions]
- [ ] CHK009 Is it defined what happens to the song being sent and to the songs after it when a factory run is stopped? [Clarity, Spec §US2.4]
- [ ] CHK010 Is a held key bounded by a number (one press, one decision), for approve as well as reject? [Measurability, Spec §FR-004, §SC-004]

## The list of questions

- [ ] CHK011 Are the three ways the list can be wrong (missing row, row without a box, other preset) each a requirement? [Completeness, Spec §FR-007, §US3]
- [ ] CHK012 Is it clear which questions are opened and which are only compared with the source? [Clarity, Spec §FR-007, Clarifications]
- [ ] CHK013 Are the questions where Enter may act limited by a stated rule rather than by example only? [Ambiguity, Spec Edge Cases, Clarifications]
- [ ] CHK014 Is the limit of the list stated for question windows that are not message boxes? [Gap, Spec §FR-007]

## Evidence and scope

- [ ] CHK015 Does every acceptance point have a planted fault with a named test? [Traceability, Spec §SC-005]
- [ ] CHK016 Is it a requirement that no test reaches a real provider, key store or personal folder? [Coverage, Spec §FR-011]
- [ ] CHK017 Is the work left to MG-4865 and MG-4866 marked as outside this feature? [Consistency, Spec Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
