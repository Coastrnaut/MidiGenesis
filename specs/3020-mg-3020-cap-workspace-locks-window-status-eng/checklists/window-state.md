# Window State Requirements Checklist (MG-3020)

**Purpose**: Unit tests for the requirements of the per-window attempt state and its source response
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## State rule

- [x] CHK001 - Are the three states defined so that every window gets exactly one? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is "never attempted" defined from recorded facts only (no request reached the transport)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK003 - Are offline-engine windows covered, both merged and not merged? [Coverage, Spec US1 scenario 4, §FR-003]
- [x] CHK004 - Are uncertain, conflicting and time-stopped-after-sending windows assigned a state? [Edge Case, Spec §Edge Cases]
- [x] CHK005 - Are the not-sent reasons enumerated and is their precedence stated? [Clarity, Spec §FR-004, Clarifications]

## Response linkage

- [x] CHK006 - Is it defined which response an accepted window and an attempted window name? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK007 - Is the missing-request-record case defined without inventing values? [Edge Case, Spec §FR-003]
- [x] CHK008 - Is the matching rule between a window and its request records stated? [Completeness, Clarifications]

## Compatibility and workspace rules

- [x] CHK009 - Is it required that existing fields keep their values and that old records keep reading with the old counts? [Consistency, Spec §FR-005, §FR-006]
- [x] CHK010 - Is it stated that no provider is contacted and nothing is resent to decide a state? [Completeness, Spec §FR-006, Assumptions]

## Privacy

- [x] CHK011 - Is the source response limited to ids, a hash, the stop reason and the failure code, with no answer text? [Privacy, Spec §Assumptions]

## Acceptance criteria

- [x] CHK012 - Is there a planted wrong state the oracle must reject for each half of the sentence (state, response)? [Measurability, Spec §SC-002]
- [x] CHK013 - Do the summary counts have a measurable invariant (they sum to the window count)? [Measurability, Spec §SC-003]
