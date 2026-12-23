# Safety Stop Requirements Checklist: MG-4119

**Purpose**: Requirements-quality review of the safety-stop specification before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the exact position of the safety-stop rule among all stream rules specified, including what outranks it? [Completeness, Spec §FR-002, contracts/safety-stop.md]
- [x] CHK002 - Are the fields of the safety-stop block named, with their source and their value when Claude Code does not give them? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the decision for old records stated in terms of the stream (which lines count, which models disqualify), not only the record's code? [Completeness, Spec §FR-008]
- [x] CHK004 - Are the requirements for what `factory status` shows defined for both new and old safety stops? [Completeness, Spec §FR-010, §FR-013]

## Requirement Clarity

- [x] CHK005 - Are the words shown to a person (message, next step, rerun refusal, status note) given verbatim and in plain language? [Clarity, Spec §FR-012, contracts/safety-stop.md]
- [x] CHK006 - Is "a recorded brief edit" defined so a reader knows what a person must do instead of a rerun? [Clarity, Spec §Assumptions]
- [x] CHK007 - Is "incomplete" defined for kept text, including what is refused for it (join, post)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 - Is the "no resend" rule stated consistently for run, rerun, interleave and the studio, with no path that sends the same request again unchanged? [Consistency, Spec §FR-008, §FR-011, §US2]
- [x] CHK009 - Do the continuation rules and the safety-stop rule agree for arms with and without allow_continuation (retry line not a continuation; safety stop classified first)? [Consistency, Spec §FR-005, §FR-006, §US3]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are the cases without a system event, with a good final answer after a retry, with a usage limit in the same result, and without a stream.jsonl each covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is it stated that a real other model still wins over a safety stop, and how a real other model is told apart from Claude Code's own messages? [Coverage, Spec §FR-003, §US1]

## Acceptance Criteria Quality

- [x] CHK012 - Are the planted faults that must make a test fail named (rule order, retry line as continuation), so the success criteria can be checked? [Measurability, Spec §SC-001]

## Non-Functional: Privacy and Honesty

- [x] CHK013 - Is it required that fixtures are made up, that real streams are never copied, and that Claude Code's explanation text is not copied into records? [Privacy, Spec §Assumptions, §Clarifications]
- [x] CHK014 - Is it required that old record files are never rewritten, with a measurable criterion? [Honesty, Spec §FR-010, §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
