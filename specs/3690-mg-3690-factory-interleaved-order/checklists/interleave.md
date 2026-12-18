# Interleave Requirements Quality Checklist: MG-3690

**Purpose**: Unit tests for the requirements on order determinism, consent coverage, resume and halt behaviour, and evidence (records, envelope)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer (the feature agent under CLAUDE.md's checklist rule) found the criterion met in spec, plan or contracts.

## Order determinism

- [x] CHK001 - Is the input to the order (canonical run and cell sequence) fully defined? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the order defined to depend only on the seed and the plan's pairs, with no host or time input? [Clarity, Spec §FR-002]
- [x] CHK003 - Is exactly what the order hash covers stated? [Clarity, Spec §Clarifications Q4, data-model]
- [x] CHK004 - Is the seed range and type specified? [Completeness, Spec §FR-001]
- [x] CHK005 - Are both determinism outcomes (same seed identical, different seed differs) measurable? [Measurability, Spec §SC-001]
- [x] CHK006 - Is an algorithm change tied to a schema version change? [Assumption, Spec §Assumptions]

## Consent coverage

- [x] CHK007 - Is it stated that each run's approved plan includes its interleave pin? [Completeness, Spec §FR-003]
- [x] CHK008 - Is the behaviour for a run without consent at its position defined? [Coverage, Spec §US2 scenario 2, §FR-007]
- [x] CHK009 - Is reuse of a run folder planned without interleave, or by another interleave, defined? [Edge Case, Spec §FR-003, §Edge Cases]

## Resume and halt

- [x] CHK010 - Is the resume point (first position without an attempt) defined without ambiguity? [Clarity, Spec §FR-004, §FR-007]
- [x] CHK011 - Is every halt cause listed, with the exit code it gives? [Completeness, Spec §FR-007, §Clarifications Q1]
- [x] CHK012 - Is the treatment of uncertain or open cells, as opposed to halts, consistent between FR-007 and the clarifications? [Consistency, Spec §FR-007, §Clarifications Q3]
- [x] CHK013 - Is a changed plan on resume refused with a named code and no sends? [Coverage, Spec §FR-008, §SC-005]
- [x] CHK014 - Is the cell cap defined across all runs of one invocation? [Clarity, Spec §FR-009]
- [x] CHK015 - Are no-resend, no-switch and no-fallback stated for the interleave? [Completeness, Spec §Edge Cases, plan constraints]

## Evidence

- [x] CHK016 - Is the order stamp defined for first attempts and reruns alike? [Completeness, Spec §FR-005]
- [x] CHK017 - Is it stated where the envelope pins the seed and hash, without a schema change? [Clarity, Spec §FR-006, research R4]
- [x] CHK018 - Is the progress file's content and write moment (after the run's record) specified? [Completeness, Spec §FR-010]
- [x] CHK019 - Is it stated that no prompt or reply text enters the new files? [Gap resolved, Spec §FR-005]
- [x] CHK020 - Are the tests limited to the mock route and dev fixtures? [Completeness, Spec §FR-011]

## Notes

- Review 2026-12-17: CHK012 and CHK019 needed spec edits. FR-007 now names the open-cell rule, and FR-005 now holds the no-text rule. Every other item was met as written.
