# Safety and Requirements Quality Checklist: Usage reader never sends a prompt (MG-3908)

**Purpose**: Requirements-quality review of the no-hidden-send, no-retry, classification and test requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion, not that code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact argument list of the usage read stated, including what is forbidden (`--bare`, any other argument)? [Completeness, Spec §FR-001] — met: FR-001 (exactly `-p` and `/usage` after prefix arguments, never `--bare`); US1 scenario 1
- [x] CHK002 - Are the protections that must not change (API-key refusal, argument check, no-live-calls switch, no credential reads) listed? [Completeness, Spec §FR-002] — met: FR-002 lists the API-key refusal, the MG-3774 argument check, the no-live-calls switch and no credential or settings reads
- [x] CHK003 - Is the content of the "possible send" record defined, and where it is written? [Completeness, Spec §FR-005] — met: FR-005 and the Clarifications (`possible_send: true` on the read's one line in usage-log.jsonl, masked text kept)

## Requirement Clarity

- [x] CHK004 - Is "looks like model prose" defined by an objective rule a reviewer can apply to any output? [Clarity, Spec §FR-004] — met: FR-004 and the Clarifications give an objective line rule (label line prefixes, first word "usage")
- [x] CHK005 - Is the person-facing pause message given in words, not only as a code? [Clarity, Spec §FR-006] — met: the Clarifications give the pause note word for word; FR-006 points to it

## Requirement Consistency

- [x] CHK006 - Are the classification rule in the Clarifications, FR-004 and the plan's research decision the same rule? [Consistency, Spec §FR-004] — met: Clarifications, FR-004 and research.md R1 state the same rule (trimmed line, the two "Current" prefixes or first word "usage", then end, space or colon)
- [x] CHK007 - Do the no-retry rule (FR-006) and MG-3773's retry rule leave no output class covered by both or neither? [Consistency, Spec §FR-006] — met: FR-006 retries only cli.usage.reader_failed and never the suspected reply; Edge Cases put empty, non-zero, time-out and partial-label output in reader_failed, so every class has one rule

## Scenario and Edge Case Coverage

- [x] CHK008 - Are empty output, non-zero exit, time-out and partial-label output each assigned a code? [Coverage, Spec §Edge Cases] — met: Edge Cases assign empty output, non-zero exit, time-out, start failure and partial-label output to cli.usage.reader_failed
- [x] CHK009 - Is the studio route's behaviour on a suspected reply (no retry, guard refusal) specified as well as the factory's? [Coverage, Spec §FR-006] — met: FR-006 last sentence and the Clarifications (studio returns the code, logs, no retry; the guard refuses with cli.usage.unknown)

## Acceptance Criteria Quality

- [x] CHK010 - Are start counts stated as exact numbers for the model-reply (1) and API-key (0) cases? [Measurability, Spec §SC-002, §SC-003] — met: SC-002 (exactly one start) and SC-003 (zero starts)
- [x] CHK011 - Do the planted test cases named in FR-008 cover every success criterion? [Traceability, Spec §FR-008] — not met at first: FR-008 did not name the API-key case (SC-003) and no criterion covered FR-009; fixed: FR-008 names it and SC-006 covers FR-009

## Dependencies and Assumptions

- [x] CHK012 - Is the boundary with MG-3907 (guard and 79% labels untouched) stated? [Assumption, Spec §Assumptions] — met: Assumptions (the send path flags and the weekly-stop figure are MG-3907's; this id leaves the guard and its labels alone)
- [x] CHK013 - Is the assumption that `-p /usage` prints the report recorded with its source and the fact it is not re-verified live? [Assumption, Spec §Assumptions] — met: Assumptions (source: Music on CLI 2.1.353; not re-verified live because agents never run the real program)

## Lead recheck (batch O report), reviewed 2026-12-22

- [x] CHK014 - Does FR-009 have a story, scenarios and a success criterion? [Coverage, Spec §FR-009] — met: US4 scenarios 1-3 and SC-006
- [x] CHK015 - Is the auth mode stated for a read that never started because the program is missing? [Edge Case, Spec §FR-003] — met: FR-003 (api_key_set when a key is set, also with no program)
- [x] CHK016 - Is it stated that the argument check refuses the old form with arguments after /usage? [Consistency, Spec §FR-002] — met: FR-002

## Notes

- Reviewed item by item on 2026-12-22 (lead audit: the first pass ticked the items without notes); CHK011 needed a spec fix.
