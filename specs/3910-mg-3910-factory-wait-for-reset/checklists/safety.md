# Safety Checklist: Factory --wait-for-reset (MG-3910)

**Purpose**: Test the requirements for hidden sends, resends, consent, account usage, visibility and unchanged behaviour
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement's wording good enough; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is the only allowed way to read usage while waiting named with its exact arguments? [Completeness, Spec §FR-004]
- [x] CHK002 Are all conditions that begin a wait listed, including a send refused at the limit? [Completeness, Spec §FR-003, Edge Cases]
- [x] CHK003 Are all conditions that end a wait listed with one code and state each? [Completeness, Spec §FR-006, §FR-007, §FR-009, §FR-010]
- [x] CHK004 Is it stated which checks are repeated before the first send after a wait? [Completeness, Spec §FR-007, §FR-008]
- [x] CHK005 Is it stated whether the cell and spend caps go on counting across a wait? [Gap, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 Is "dropped" defined with exact comparisons for both limits and for a missing five-hour figure? [Clarity, Spec §FR-007]
- [x] CHK007 Is the poll interval defined by its start and end points, default and range? [Clarity, Spec §FR-004]
- [x] CHK008 Is "unsent" defined so that uncertain, refused, held and failed cells are excluded? [Clarity, Spec §FR-008]
- [x] CHK009 Is it clear what a poll is when the reader reads a failed report again? [Ambiguity, Spec §FR-004, Clarifications]

## Requirement Consistency

- [x] CHK010 Do the state "paused, never stopped" and the STOP and takeover endings agree? [Consistency, Spec §FR-003, §FR-010]
- [x] CHK011 Do the consent age limit and the longest wait fit together, and is the person told? [Consistency, Spec §FR-012]
- [x] CHK012 Are the refused options consistent between the spec and the contract? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK013 Can "no poll is a cell, attempt or send" be measured from the run folder? [Measurability, Spec §FR-005, §SC-002]
- [x] CHK014 Can "without the flag nothing changes" be judged objectively? [Measurability, Spec §FR-001, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 Are a crash during a wait and the start after it covered? [Coverage, Recovery, Edge Cases]
- [x] CHK016 Is a quiet window during a wait covered? [Coverage, Edge Cases]
- [x] CHK017 Is a send with an unsettled receipt at the limit covered? [Coverage, Edge Cases]
- [x] CHK018 Is an interleaved batch covered, including which folder controls the wait? [Coverage, Clarifications]

## Privacy and Dependencies

- [x] CHK019 Is it stated that tests never start the real program or a network connection? [Completeness, Spec §FR-014]
- [x] CHK020 Are the existing features the wait depends on named with their relevant rules? [Dependency, Spec §What already exists]
- [x] CHK021 Is an API-key variable that is set during a wait covered? [Gap, Spec §FR-006]

## Notes

- Reviewed item by item on 2026-12-22 against spec, plan and contract. Three gaps were found and fixed in spec.md before
  ticking: CHK005 (caps count over the whole command, FR-008), CHK010 (what "never stopped" covers, FR-003) and CHK021
  (API-key refusal named in FR-006).
