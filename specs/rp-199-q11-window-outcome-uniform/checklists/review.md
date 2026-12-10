# Review Checklist: Q11 window outcome, uniform or prospective (RP-199)

**Purpose**: Unit tests for the requirements text of RP-199 (rule decidability, negative/positive coverage,
uniformity, variant B consequence, design placement) before tasks and implement.
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are required windows, window outcome values and the linkage fields all required in the rule? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the three named negatives (missing result, truncated accepted answer, offline material) required? [Completeness, Spec §FR-005, Input]
- [x] CHK003 - Are positives (clean, recovered truncation, commentary omitted, repaired refusal-like text, identical duplicates) required? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the variant record template with refusal conditions required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "offline musical material" recognisable from stated fields, not judgement? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 - Is "recovered truncation" bounded (same window, registered attempts, own linkage)? [Clarity, Clarifications]
- [x] CHK007 - Is "contradiction with a written role outcome" defined by example and rule? [Clarity, Clarifications]
- [x] CHK008 - Is the failing stop-reason list explicit, with refusal tied to the pinned signal? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 - Does the uniform-A / prospective-B rule match design v6.5 §6 [v6.2: N1] (B iff the F0 exit receipt is not PASS, rule in H1)? [Consistency, Spec §FR-003]
- [x] CHK010 - Is the variant B consequence for Q10 consistent with the RP-198 Q10 rule (applied in B only)? [Consistency, Spec §FR-004]
- [x] CHK011 - Is study-level blocking (schema missing on the candidate) kept distinct from per-song failure? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Can "negatives fail and positives pass" be scored per fixture from expected values? [Measurability, Spec §SC-001]
- [x] CHK013 - Are design placement, fixture report and RT PASS stated as owed by others (blocked)? [Acceptance Criteria, Spec §SC-004..006]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are halts with `not_attempted` windows, conflicting duplicates and missing result.json covered? [Edge Case, Spec §Edge Cases, §FR-005]
- [x] CHK015 - Is the rewritten-stop-reason planted negative (result.json `end_turn`, wire `max_tokens`) covered? [Coverage, Spec §US1]
- [x] CHK016 - Is the mixed ten/eleven-check protocol draft covered as a refusal case? [Coverage, Spec §US3]

## Dependencies and Non-Functional

- [x] CHK017 - Is the input-file (not ledger-edge) relationship to MG-1134 stated? [Dependency, Spec §Input]
- [x] CHK018 - Is the design edit left to the design writer, with this feature only handing over the hash? [Dependency, Spec §FR-007]
- [x] CHK019 - Are outcome-blindness, zero spend and no product change required? [Non-Functional, Spec §FR-008]
- [x] CHK020 - Is a cause class (model / instrument / ambiguous) required for every failing window, consistent with design v6.5 §7 and RP-198? [Consistency, Spec §FR-009]

## Notes

- Evaluated by the writer at the research lead's request; unmet items are fixed in the spec or plan before ticking.
