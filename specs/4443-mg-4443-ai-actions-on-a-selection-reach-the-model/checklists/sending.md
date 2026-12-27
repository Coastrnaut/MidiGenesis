# Sending Checklist: Regenerate, Vary and Revise reach the connected model

**Purpose**: Review the quality of the requirements on sending, Cancel, closing, consent and records
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written. Every box stays open for a reader who did not write the spec.

## Requirement Completeness

- [ ] CHK001 - Is it stated for each of the three actions and for both kinds of models that the request must be sent? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the number of requests for one press defined for one and for several alternatives? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is it listed which controls are off while a request runs, and which stay on? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is every place of the studio that sends a provider request listed with a finding? [Completeness, Spec §FR-015, research §2]
- [ ] CHK005 - Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-014, Assumptions]

## Requirement Clarity

- [ ] CHK006 - Is it clear what happens to an answer that arrives after Cancel? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK007 - Is "paid request" defined, also for a local model and a stand-in? [Clarity, Spec §Words]
- [ ] CHK008 - Is it clear when a window closes by itself after Stop and when it stays open? [Clarity, Spec §FR-010]
- [ ] CHK009 - Is "the rest of the studio stays usable" bounded by examples that can be tried? [Clarity, Spec §US2-4]

## Requirement Consistency

- [ ] CHK010 - Are the words of the closing question the same as in MG-4399 and MG-4441? [Consistency, contract, Spec §FR-008, §FR-009]
- [ ] CHK011 - Do the rules on refused and unstored answers agree with MG-4048, MG-4131 and MG-4400? [Consistency, Spec §FR-004]
- [ ] CHK012 - Is the difference to the row of MG-4441's table about these actions named? [Consistency, research §3]

## Scenario Coverage

- [ ] CHK013 - Are requirements defined for a model that is asked by an action and by "Compose with AI" at the same time? [Coverage, Spec §FR-013]
- [ ] CHK014 - Are requirements defined for a change of the network settings between two alternatives? [Coverage, Spec §US4-3]
- [ ] CHK015 - Are requirements defined for a second action window? [Coverage, Spec §FR-007]
- [ ] CHK016 - Are edits of the song during the request addressed? [Coverage, Spec §US2-4, Edge Cases]
- [ ] CHK017 - Is closing addressed for the action window and for the studio, with a real model, a stand-in and the offline engine? [Coverage, Spec §US3, Edge Cases]

## Edge Case Coverage

- [ ] CHK018 - Is it defined what happens when the answer arrives while the question is open? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is it defined what happens when an answer can't be stored during closing? [Edge Case, Spec §US3-5]

## Security and Privacy

- [ ] CHK020 - Is it required that consent, rights, privacy, limits and network rules act before each send, and that No sends nothing? [Security, Spec §FR-011]
- [ ] CHK021 - Is a silent switch to another provider or to the offline engine excluded? [Security, Spec §FR-012]

## Acceptance Criteria Quality

- [ ] CHK022 - Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK023 - Does each rule have a planted fault that a named test must find? [Measurability, quickstart]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
