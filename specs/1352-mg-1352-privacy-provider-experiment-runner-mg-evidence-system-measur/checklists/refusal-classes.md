# Refusal Classes Requirements Quality Checklist: MG-1352

**Purpose**: Requirements quality of the request classes, song outcomes and the refusal halt check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Is every request class defined with the recorded fields that decide it? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK002 - Are all raw stop-reason values that mean a refusal listed, for every provider route the client uses? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the song outcome priority stated for songs with several kinds of problem? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the report contents and exit codes stated? [Completeness, Spec §FR-006, §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "cut at the output limit" and "unreadable answer" tied to recorded codes? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the refusal rate's denominator defined? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "go to repair" stated as an eligibility outcome rather than a claim that a repair was sent? [Clarity, Spec §US2, §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Do the class rules in the spec and research.md agree (unknown stop reason, refusal kind without refusal stop reason)? [Consistency]
- [ ] CHK009 - Is the split of responsibility with MG-1370 (product-side stop) stated without overlap? [Consistency, Spec §Input, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the planted fault (every non-200 counted as a refusal) an explicit scenario with expected classes? [Acceptance Criteria, Spec §US1]
- [ ] CHK011 - Are the success criteria exact counts (12 of 12, 5 of 5, rate 1/5)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are uncertain requests, cap refusals before dispatch and requests failed before sending covered? [Coverage, Spec §Edge Cases, §Clarifications]
- [ ] CHK013 - Are damaged files, older records without stop reasons and the one-file-per-song rule covered? [Coverage, Exception Flow]
- [ ] CHK014 - Is a request dispatched after a refusal defined as a failure with a code and position? [Coverage, Spec §FR-005]

## Non-Functional (privacy, offline, honesty)

- [ ] CHK015 - Is answer text excluded from the report, with unknown stop reasons kept as bounded codes? [Privacy, Spec §FR-006, §Edge Cases]
- [ ] CHK016 - Are zero connections, no program start and no credential or environment reads stated? [Offline, Spec §FR-007, §FR-009]
- [ ] CHK017 - Is the mock label declared and never real evidence? [Honesty, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK018 - Is the operator-only part (paid runs) stated plainly? [Assumption, Spec §Background]
- [ ] CHK019 - Is the sibling MG-1351's use of the same wire logs noted? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
