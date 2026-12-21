# Tempo Range vs Accelerando Requirements Checklist: MG-2550

**Purpose**: Unit tests for the requirements of MG-2550 (steady range vs accelerando): completeness, clarity of the
detection rule and per-bar formula, consistency with MG-064/MG-513, byte-identity, edge cases, measurability.
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met. Reviewed by the feature agent on 2026-12-20 under the
autonomous-run rule; items that failed first were fixed in spec.md (noted inline) before ticking.

## Requirement Completeness

- [x] CHK001 Is the full list of accelerando words, their matching (whole words, any case) and their position rule stated? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 Is it stated which stated tempo is used when the prompt holds several? [Completeness, Spec §FR-002] (fixed: "when the prompt's first stated tempo is that range", plus an edge case)
- [x] CHK003 Are the plan's new field, its JSON name, its range and when it is written specified? [Completeness, Spec §FR-003]
- [x] CHK004 Is the announcement wording requirement stated for the accelerando case? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is the per-bar tempo formula exact, including bar counting from 0 and the one-bar case? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK006 Is "start" and "end" tempo tied to the first and second bound of the range? [Clarity, Spec §FR-002]
- [x] CHK007 Is rounding of the per-bar tempos defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Is the steady-range rule consistent with the existing MG-064 midpoint reading? [Consistency, Spec §FR-001, US2]
- [x] CHK009 Does the timing claim rely on the MG-513 exact tempo map rather than listening? [Consistency, Assumptions]
- [x] CHK010 Do the acceptance scenarios (plan tempo 120, end 128) agree with FR-002 (first bound is the start)? [Consistency, US1, FR-002]

## Acceptance Criteria Quality

- [x] CHK011 Can "each bar shorter than the last" be measured objectively? [Measurability, Spec §SC-001]
- [x] CHK012 Is byte-identity for non-accelerando prompts measurable (plan JSON, one tempo event)? [Measurability, Spec §SC-002, FR-006]
- [x] CHK013 Is a planted revert named that the acceptance test must catch? [Measurability, Spec §SC-003]

## Edge Case Coverage

- [x] CHK014 Are the no-range, clamped-range, falling-pair, equal-end and one-bar cases specified? [Edge Case, Spec §Edge Cases] (fixed: falling pair and equal end added)
- [x] CHK015 Is the refusal for an invalid tempo_end (code and range) specified? [Edge Case, Spec §Edge Cases, contract]

## Dependencies & Assumptions

- [x] CHK016 Are scope exclusions (ritardando, model instruction changes, smoother curves, listening) stated? [Assumption, Spec §Assumptions, Edge Cases]

## Notes

- `/speckit-implement` reads these markers and does not change them.
