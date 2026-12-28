# Stale-Refusal Requirements Quality Checklist: MG-4670

**Purpose**: Unit tests for the requirements of MG-4670 (lost work through a proposal prepared on an older version)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Outside review 2026-12-25: all items judged against spec, plan and contracts and met. CHK015: the three-way merge stays
an open owner decision outside this id, recorded with its default (refuse).

## Requirement Completeness

- [ ] CHK001 - Is the condition for refusal stated in terms of the proposal's own base, independent of the caller's token? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it specified what happens to the refused proposal after the refusal? [Completeness, Spec §FR-003]
- [ ] CHK003 - Does the spec state that nothing is written (no version, no event) on refusal? [Completeness, Spec §Edge Cases]
- [ ] CHK004 - Are the studio accept paths covered by a stated requirement, not only by the Background trace? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "base revision" defined precisely enough (whole token vs revision id) to decide a mismatch? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the refusal message content specified (which tokens, what next step) and marked as owner wording? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is the order of refusal checks (session, song, role, proposal, base) unambiguous? [Clarity, Contract]

## Requirement Consistency

- [ ] CHK008 - Is the refusal code consistent with the service's existing stale refusal and with MG-3757 FR-004? [Consistency, Spec §FR-001]
- [ ] CHK009 - Do FR-003 (proposal kept) and FR-004 (proposal removed after success) agree on the proposal lifecycle in data-model.md? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Does every FR carry a Given/When/Then and a planted fault that turns a named test red? [Measurability, Spec §FR-001..FR-005]
- [ ] CHK011 - Is "the song is unchanged" measurable (head token and content hash)? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are the cases "caller token old", "caller token head, proposal old", "both on head" all covered? [Coverage, Spec §US1]
- [ ] CHK013 - Is a repeated commit of a refused proposal covered? [Coverage, Spec §FR-003]
- [ ] CHK014 - Is the role-restricted session's precedence over the new check stated? [Edge Case, Spec §Edge Cases]

## Dependencies, Assumptions and Open Decisions

- [ ] CHK015 - Is the rejected alternative (three-way merge) recorded with its reason and left as an owner decision? [Assumption, Spec §Clarifications]
- [ ] CHK016 - Is the in-memory-only assumption for MCP songs referenced to its source requirement? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Does the spec state that the MCP tool catalogue and schemas do not change? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
