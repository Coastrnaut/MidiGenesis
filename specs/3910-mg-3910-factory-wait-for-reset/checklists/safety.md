# Safety Checklist: Factory --wait-for-reset (MG-3910)

**Purpose**: Test the requirements for hidden sends, resends, consent, account usage, visibility and unchanged behaviour
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement's wording good enough; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is the only allowed way to read usage while waiting named with its exact arguments? [Completeness, Spec §FR-004] — FR-004: exactly -p /usage through the MG-3908 reader
- [x] CHK002 Are all conditions that begin a wait listed, including a send refused at the limit? [Completeness, Spec §FR-003, Edge Cases] — FR-003 (a reading at or above a limit, or without figures); FR-016 (a rejected window, a named session or weekly limit); Edge Cases (cli.usage_limit confirmed or without figures)
- [x] CHK003 Are all conditions that end a wait listed with one code and state each? [Completeness, Spec §FR-006, §FR-007, §FR-009, §FR-010] — FR-006, FR-007, FR-009, FR-010, FR-016, with states in the contract's code table (extra usage and the changed login were missing there, added)
- [x] CHK004 Is it stated which checks are repeated before the first send after a wait? [Completeness, Spec §FR-007, §FR-008] — FR-007 plan and consent; FR-008 all per-send checks
- [x] CHK005 Is it stated whether the cell and spend caps go on counting across a wait? [Gap, Spec §FR-008] — FR-008, last sentence

## Requirement Clarity

- [x] CHK006 Is "dropped" defined with exact comparisons for both limits and for a missing five-hour figure? [Clarity, Spec §FR-007] — FR-007: under 100%, under the pause limit, or not reported
- [x] CHK007 Is the poll interval defined by its start and end points, default and range? [Clarity, Spec §FR-004] — FR-004: from the wait's start, then from the previous poll's end; 10 minutes, 5 to 120
- [x] CHK008 Is "unsent" defined so that uncertain, refused, held and failed cells are excluded? [Clarity, Spec §FR-008] — FR-008: no attempt when the run began and still none; the four states are named
- [x] CHK009 Is it clear what a poll is when the reader reads a failed report again? [Ambiguity, Spec §FR-004, Clarifications] — FR-004 last sentence and the first clarification

## Requirement Consistency

- [x] CHK010 Do the state "paused, never stopped" and the STOP and takeover endings agree? [Consistency, Spec §FR-003, §FR-010] — FR-003 refers to FR-010 for the two exceptions
- [x] CHK011 Do the consent age limit and the longest wait fit together, and is the person told? [Consistency, Spec §FR-012] — FR-012: the first message says until when the consent holds
- [x] CHK012 Are the refused options consistent between the spec and the contract? [Consistency, Spec §FR-002] — was not met: the contract also refuses options without the flag, out of range or an interval above the wait; now in FR-002

## Acceptance Criteria Quality

- [x] CHK013 Can "no poll is a cell, attempt or send" be measured from the run folder? [Measurability, Spec §FR-005, §SC-002] — FR-005 and SC-002 count cells, attempts and sends
- [x] CHK014 Can "without the flag nothing changes" be judged objectively? [Measurability, Spec §FR-001, §SC-004] — FR-001 lists states, codes, exits, lines and bytes; SC-004 the earlier tests

## Scenario and Edge Case Coverage

- [x] CHK015 Are a crash during a wait and the start after it covered? [Coverage, Recovery, Edge Cases] — Edge Cases: the process or the computer stops during the wait
- [x] CHK016 Is a quiet window during a wait covered? [Coverage, Edge Cases] — Edge Cases: the poll waits until the quiet file is gone
- [x] CHK017 Is a send with an unsettled receipt at the limit covered? [Coverage, Edge Cases] — Edge Cases: the run waits; it ends with factory.usage_unsettled only after a refusal of the reader
- [x] CHK018 Is an interleaved batch covered, including which folder controls the wait? [Coverage, Clarifications] — third clarification and the interleave edge case

## Privacy and Dependencies

- [x] CHK019 Is it stated that tests never start the real program or a network connection? [Completeness, Spec §FR-014] — FR-014
- [x] CHK020 Are the existing features the wait depends on named with their relevant rules? [Dependency, Spec §What already exists] — What already exists: MG-3656, 3669, 3675, 3769, 3907, 3908 with their rules
- [x] CHK021 Is an API-key variable that is set during a wait covered? [Gap, Spec §FR-006] — FR-006 names the API-key variable

## Missing figures

- [x] CHK022 Is a refusal of the reader kept apart from a report without figures, with one result each? [Clarity, Spec §FR-006, §FR-015] — FR-006 names the two refusals; FR-015 covers every other case
- [x] CHK023 Is it excluded that missing figures count as 0% or let a song be sent? [Safety, Spec §FR-015, §SC-005] — FR-015 last sentence; SC-005
- [x] CHK024 Does waiting without figures have an end? [Coverage, Spec §FR-015, §FR-009] — FR-015: until the maximum wait of FR-009

## Notes

- Reviewed item by item on 2026-12-22 against spec, plan and contract. Three gaps were found and fixed in spec.md before
  ticking: CHK005 (caps count over the whole command, FR-008), CHK010 (what "never stopped" covers, FR-003) and CHK021
  (API-key refusal named in FR-006).
- CHK002, CHK003, CHK017 and CHK021 were judged again and CHK022 to CHK024 added after the change on the same day.
