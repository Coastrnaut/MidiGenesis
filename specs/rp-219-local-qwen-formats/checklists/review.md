# Review Checklist: Local Qwen and formats (RP-219)

**Purpose**: Unit tests for the requirements text (outcome blindness, local only, pre-run commit, declared contrasts,
converter honesty)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are the four cells, prompt count and seeds fixed in the requirements? [Completeness, Spec §FR-010, §Clarifications]
- [x] CHK002 Are the log fields named per call (binary sha256, model id, server, settings, outcome, notes, tokens, time)? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK003 Is what is out of scope stated (row 63 paraphrase arm, R-12 offline half, export formats)? [Gap, Spec §FR-011] (fixed)
- [x] CHK004 Is it stated where raw model outputs are kept and that only paths and hashes are committed? [Gap, Spec §FR-012] (fixed)

## Requirement Clarity

- [x] CHK005 Is "constrained envelope" defined concretely (schema-constrained structured output wrapping the same MGL payload)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "admitted" tied to a named stage and a released converter or checker per format? [Clarity, Spec §FR-005, US1 scenario 2]
- [x] CHK007 Are the contrast summaries specified (Wilson interval per cell, paired counts), with "descriptive only"? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 Do the log count in FR-004 and SC-002 match the four cells? [Consistency]
- [x] CHK009 Is the converter wording ("released converter") used the same way in the stories, FR and entities? [Consistency] (fixed during clarify)

## Scenario and Edge Case Coverage

- [x] CHK010 Are model-unreachable, seed-ignored, timeout and truncation cases given outcomes? [Coverage, Spec §Edge Cases]
- [x] CHK011 Is the case where the local server lacks structured output covered (Q2 `not_run`)? [Gap, Spec §Edge Cases] (fixed)
- [x] CHK012 Is a model id or quantisation mismatch handled as a stop and deviation? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Claims

- [x] CHK013 Are loopback-only, no remote fallback and 0 USD stated as requirements and measured? [Non-Functional, Spec §FR-003, §SC-003]
- [x] CHK014 Is the T1 comparison rule (only if bench options match) stated? [Dependency, Spec §Edge Cases]
- [x] CHK015 Are prompt exclusions (holdout, E63, R6-141 held-out, 400 USD briefs) stated? [Coverage, Spec §Edge Cases]
- [x] CHK016 Are claims bounded to admission under the stated settings, with no pooling? [Completeness, Spec §FR-007]

## Notes

- Fixes: CHK003 FR-011; CHK004 FR-012; CHK011 edge case. 16/16 ticked on 2026-12-10.
