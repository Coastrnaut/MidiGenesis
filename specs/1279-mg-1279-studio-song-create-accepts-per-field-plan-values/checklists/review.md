# Requirements Review Checklist: `studio song create` accepts per-field plan values

**Purpose**: Requirements-quality review (completeness, clarity, consistency, edge cases, durability, offline)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Is the closed set of accepted field names specified? [Completeness, Spec §FR-001]
- [x] CHK002 Are all fields of a recorded decision listed (field, brief, plan, decision, source)? [Completeness, Spec §FR-004]
- [x] CHK003 Are all places the decisions must be readable from named (adoption record, flow record, result, status)? [Completeness, Spec §FR-005]
- [x] CHK004 Is the refusal code, exit code and message content for an unknown field specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 Is "conflict" defined (plan value differs from the brief value for that field)? [Clarity, Spec §US1]
- [x] CHK006 Is the repeat semantics of the flag (one field per flag, several flags) unambiguous? [Clarity, Spec §FR-001]
- [x] CHK007 Is "run manifest" pinned to a concrete record? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 Do FR-003 (decide at review) and FR-004 (record at adoption) describe the same decision list? [Consistency]
- [x] CHK009 Is the late-flag rule (FR-007) consistent with resuming a flow that stopped at review? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK010 Do SC-001..SC-003 use counts or exact values that a test can check? [Measurability]
- [x] CHK011 Does each AC have a planted failing case (ignored flag, flag taking all fields, memory-only record, silently ignored unknown field)? [Acceptance]

## Scenario and Edge Case Coverage

- [x] CHK012 Is the no-conflict case for a named field defined? [Edge Case, Spec §FR-006]
- [x] CHK013 Is the unappliable plan value case defined? [Edge Case]
- [x] CHK014 Is `--until brief|plan|review` with the flag defined? [Edge Case]
- [x] CHK015 Is the offline built-in planner case defined? [Edge Case]

## Non-Functional, Offline and Owner Decisions

- [x] CHK016 Is FC-039 (prompt unchanged) stated as a requirement? [Spec §FR-008]
- [x] CHK017 Is the offline/mock-only test rule stated? [Spec §FR-009]
- [x] CHK018 Is "nothing saved or sent before refusal" stated for the unknown field? [Spec §FR-002]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
- Review 2026-12-12 (lead agent): 18/18 met after two spec fixes. CHK005: "Conflict" added to Key Entities. CHK009:
  edge case added for a flow stopped at review and resumed to generate (resuming flags decide; without flags the
  recorded list is reused; only an adopted plan refuses a flag). Others met as written.
