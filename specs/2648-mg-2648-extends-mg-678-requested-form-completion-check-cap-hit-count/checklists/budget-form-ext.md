# Budget and Form Extension Requirements Quality Checklist: MG-2648

**Purpose**: Unit tests for the requirements of the step allowance, wait bound, late cancellation, section order,
scope statement and truncation counts
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the step allowance's unit (first-try calls) and the treatment of retries stated? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the wait bound's unit, range and "no check" value stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the pace-wait formula given exactly, including the one-call and pace-off cases? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK004 - Are all refusal codes named, including invalid inputs? [Completeness, Spec §FR-001, FR-002, Edge Cases]
- [x] CHK005 - Is the definition of a late cancellation stated in terms of whether the request was handed over? [Completeness, Spec §FR-004]
- [x] CHK006 - Are all section-order statuses and their conditions defined? [Completeness, Spec §FR-005]
- [x] CHK007 - Are the items of the scope statement listed exactly? [Completeness, Spec §FR-007, User Story 3]

## Requirement Clarity

- [x] CHK008 - Is "independently" made concrete (every verdict computed and reported; the gate names every failure)? [Clarity, Spec §FR-003]
- [x] CHK009 - Is the label comparison rule (case, surrounding spaces, shorter list) unambiguous? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK010 - Is "truncated" defined by one stored signal, with the no-stop-reason case separated? [Clarity, Spec §FR-008, Clarifications]

## Requirement Consistency

- [x] CHK011 - Do the section-order finding and the existing sections field avoid reporting the same fault twice? [Consistency, Spec §Clarifications, Edge Cases]
- [x] CHK012 - Is the retry-wait worst case consistently informational (never a refusal) across story, edge cases and FR? [Consistency, Spec User Story 1, FR-002]
- [x] CHK013 - Is the MG-678 cap-hit output kept unchanged while the combined counters carry the scope? [Consistency, Spec User Story 3 §2, FR-007]

## Acceptance Criteria Quality

- [x] CHK014 - Does each ledger AC trace to a story, FR and SC? [Traceability, Spec §Traceability]
- [x] CHK015 - Are SC-001..SC-006 countable with exact expected values? [Measurability, Spec §Success Criteria]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are the all-fail, single-fail and none-fail precheck combinations covered? [Coverage, Spec User Story 1]
- [x] CHK017 - Are briefs without labels, songs with different counts and zero-call plans covered? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Are refused-before-send attempts excluded from both late-cancel and truncation counts? [Coverage, Spec User Story 1 §4, User Story 4 §2]

## Old Route, Privacy and No-Send

- [x] CHK019 - Is it stated that calls without the new inputs give the MG-678 result and the three MG-678 tests stay unchanged? [Completeness, Spec §FR-006, SC-006, User Story 1 §5]
- [x] CHK020 - Are reports limited to labels, numbers and field values (no prompt, response, credential or path)? [Coverage, Spec §FR-010]
- [x] CHK021 - Is it stated that nothing sends, retries or switches provider and tests use mocks only with zero outbound connections? [Coverage, Spec §FR-009, FR-010]
- [x] CHK022 - Is the absence of any CLI command, exit code or GUI part stated? [Scope, Spec §FR-010]

## Review notes (2026-12-22, slot 2, per item, before implement)

- CHK001: FR-001 and Clarifications Q1 (first-try calls; retry worst case is information).
- CHK002: FR-002 and Clarifications Q2 (milliseconds, 1..86,400,000, 0 or absent = no check).
- CHK003: FR-002 ((calls - 1) x ceil(60,000 / rpm)); Edge Cases (one call never waits; pace off = no check).
- CHK004: FR-001 `budget.plan_over_steps`, FR-002 `budget.plan_wait_over_bound` and `budget.plan_invalid`; Edge Cases
  (negative allowance `budget.plan_invalid`).
- CHK005: FR-004 and Clarifications Q3 (handed over to the provider = sent).
- CHK006: FR-005 (delivered, missing, not_stated with conditions).
- CHK007: FR-007 (human-referenced soft bands, genre soft ranges, musical quality) and US3 scenario 1 (checks list).
- CHK008: FR-003 (each verdict computed and reported; every failure named).
- CHK009: FR-005 and Clarifications Q4 (case, surrounding spaces, shorter list).
- CHK010: FR-008 and Clarifications Q5 (max-tokens stop; no stop reason = stop_unknown).
- CHK011: Clarifications Q4 and Edge Cases (count difference stays with the sections field).
- CHK012: US1, Edge Cases and FR-002 all make the retry-wait worst case information (`may_exceed`), never a refusal.
- CHK013: US3 scenario 2 and FR-007 (combined counters carry the scope; FR-006 and SC-006 keep MG-678 output).
- CHK014: Traceability (AC-1..AC-4 and old route).
- CHK015: SC-001..SC-006 give exact counts or named passing tests.
- CHK016: US1 scenarios 3 (all fail), 1-2 (single), 6 (none).
- CHK017: US2 scenario 3 and Edge Cases (no labels, different counts, zero calls).
- CHK018: US1 scenario 4 and US4 scenario 2.
- CHK019: US1 scenario 5, FR-006 and SC-006 (checked: core.r6_requested_form compares fields, not whole bytes).
- CHK020: FR-010.
- CHK021: FR-009 and FR-010.
- CHK022: FR-010 (no CLI command, exit code or GUI part).
