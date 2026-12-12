# Provider Safety and Record Checklist: Truncated role answers, no silent offline fallback

**Purpose**: Unit tests for the requirements of MG-1141 (no silent fallback, no resend, mocks never real, byte
identity of earlier records, Q11 fail-closed)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality item satisfied; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are all role outcome fields named with their types and meanings? [Completeness, Spec §FR-001]
- [x] CHK002 Is every fallback reason code listed, and is each failure class mapped to exactly one code? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK003 Are the run-record fields listed with their location (generation, final, top level, wire totals)? [Completeness, Spec §FR-003]
- [x] CHK004 Are the test names for each acceptance item stated? [Completeness, Spec §FR-009]
- [x] CHK005 Are the deferred parts (GUI notice, fallback_effect, resume fields, studio/MCP views) named with the reason they can wait? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK006 Is "truncated" defined by stop reason for both Claude and local servers, with and without text? [Clarity, Spec §FR-002]
- [x] CHK007 Is "fallback" defined so that a role that never consulted a provider is distinguishable from one that fell back? [Clarity, Spec §Clarifications, FR-004]
- [x] CHK008 Is the exact warning wording given? [Clarity, Spec §FR-004]
- [x] CHK009 Is "song record" defined? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 Are the Q11 conditions consistent with the record flags (all_roles_model_written, roles_fallback) defined in FR-003 and FR-006? [Consistency, Spec §FR-006, FR-008]
- [x] CHK011 Is the context-window case consistently excluded from truncation in FR-002, US1 scenario 4 and the wire totals? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Are the success criteria countable (exact counts of events, warnings, requests)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK013 Is the byte-identity criterion bounded to earlier fields, excluding run-time values? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK014 Are partial-text, empty-text, tool-loop and local `length` truncations each covered by a scenario? [Coverage, Spec §US1]
- [x] CHK015 Is the step with two outcomes (hidden second provenance) covered? [Coverage, Spec §US2 scenario 2]
- [x] CHK016 Are budget, cancel, refusal, invalid-answer and provider-failure fallbacks covered by edge cases? [Coverage, Spec §Edge Cases]
- [x] CHK017 Is the resumed run (appended wire log) addressed for the wire totals? [Coverage, Spec §Edge Cases]

## Non-Functional (safety, privacy, honesty)

- [x] CHK018 Is the no-automatic-resend rule stated with a measurable criterion? [Security, Spec §FR-005, SC-003]
- [x] CHK019 Is it stated that exit codes do not change and the qualification reads fields, not exit codes? [Spec §FR-005, §FR-008]
- [x] CHK020 Is it stated that mocks never count as model-written? [Honesty, Spec §FR-006, US1 scenario 5]
- [x] CHK021 Is it stated that no provider is contacted and no network use is added? [Security, Spec §FR-010]
- [x] CHK022 Is it stated that the recorded reason texts are the existing (redacted) texts and no prompt or answer text is recorded? [Privacy, Spec §FR-011]
- [x] CHK023 Is the Q11 oracle's independence from product code required? [Independence, Spec §FR-008]
- [x] CHK024 Is fail-closed behaviour required for missing fields, unreadable logs and missing role labels? [Spec §FR-008, US3 scenario 2]

## Dependencies & Assumptions

- [x] CHK025 Is the dependency on MG-1128's wire `role` label stated? [Dependency, Spec §Assumptions]
- [x] CHK026 Is the boundary with MG-1128 (plan stage only) stated? [Scope, Spec §Input]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
