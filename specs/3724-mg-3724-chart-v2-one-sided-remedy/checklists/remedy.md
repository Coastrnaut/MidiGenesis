# Remedy Requirements Quality Checklist: CHART v2 remedy

**Purpose**: Unit tests for the requirements of the v2 rules files and the rerun
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the item satisfied (autonomous run at the lead's request).

## Requirement Completeness

- [x] CHK001 - Is the rule that selects a genre's changed families stated with its data source and operator set? [Completeness, Spec §FR-001, research R1]
- [x] CHK002 - Are the new file names, id, version and where the note lives specified? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Is the treatment of p25/p75 for re-roled terms specified? [Completeness, Spec §Clarifications]
- [x] CHK004 - Is groove_lock's handling (report only) stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "rise" defined measurably (noise, attribution to family, exclusions)? [Clarity, Spec §FR-001]
- [x] CHK006 - Is "one-sided" defined by side (lower fails below P5, upper above P95)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is AC-2's "unchanged genres" reconciled with energy_arc changing in every genre? [Consistency, Spec §Clarifications]
- [x] CHK008 - Is the never-overwrite rule consistent between FR-002, SC-002 and the plan's hash check? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 - Do AC-1..AC-4 map to measurable SC-001..SC-003 and FR-005? [Measurability, Spec §SC]
- [x] CHK010 - Is the fallback rerun with floor 0 tied to a measurable trigger (C6 or C7 fails)? [Measurability, Spec §User Story 3]

## Edge Cases and Dependencies

- [x] CHK011 - Is a family losing all graded terms addressed, including the reader's one-graded-term rule? [Edge Case, Spec §Clarifications]
- [x] CHK012 - Are Rock (unlocked) and the Funk alias addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the dependency on the branch binary (MG-3716..3722) for the rerun stated? [Dependency, Spec §User Story 3]
- [x] CHK014 - Is the pooled bar's genre set (7 locked, Rock reported separately and in the 8-genre pool) stated? [Clarity, Spec §Clarifications]
- [x] CHK015 - Are the rerun's scripts, binary location and worker limit recorded so the run can be reproduced? [Completeness, Plan §Rerun design]

## Round 2 (decision 309, research §22; added 2026-12-19)

CHK001-CHK015 above review round 1's withdrawn v2 one-sided scope and are kept as its record.

- [x] CHK016 - Is the family set of an edit's CHART defined by a measurable status in the parent? [Clarity, Spec §Clarifications, §FR-001]
- [x] CHK017 - Is the value of a parent-scored family that is unscored in the edit specified? [Completeness, Spec §FR-001]
- [x] CHK018 - Is the treatment of a family scored only in the edit specified? [Completeness, Spec §FR-001]
- [x] CHK019 - Are the cap's formula, its two families and its genre scope stated? [Clarity, Spec §FR-002]
- [x] CHK020 - Is the order of R1 and R2 stated for a capped family unscored in the edit or the parent? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is "single-song score unchanged" consistent across FR-003, Clarifications and the contract? [Consistency, Spec §FR-003]
- [x] CHK022 - Are the check report's new keys (own, parent, credited, graded_own) defined? [Completeness, Spec §FR-004, data-model]
- [x] CHK023 - Is R3's trigger quantified, including which sets it reads? [Clarity, Spec §User Story 3]
- [x] CHK024 - Are the §9 bars listed with their thresholds, sets and rise definition? [Measurability, Spec §FR-006a]
- [x] CHK025 - Is the identity criterion measurable (median 0.870, 114 below 0.90, per-family differences)? [Measurability, Spec §SC-002]
- [x] CHK026 - Is headroom defined so it can be computed from a single-song result? [Clarity, Spec §Key Entities, §Clarifications]
- [x] CHK027 - Do the three planted cases map to a success criterion? [Traceability, Spec §SC-001]
- [x] CHK028 - Is the disposition on a failing bar (no re-lock, option A default, no tuning) specified? [Completeness, Spec §FR-006]
- [x] CHK029 - Is the counts-only rule for committed files stated? [Completeness, Spec §FR-007]
- [x] CHK030 - Is the lock/ integrity dependency stated with a measurable check? [Dependency, Spec §FR-005, §SC-004]
- [x] CHK031 - Is the disclosure that the rules were written after §21's result recorded? [Assumption, Spec §Input]
- [x] CHK032 - Is the gate's role in the credited CHART stated? [Consistency, Spec §Edge Cases]
- [x] CHK033 - Are the hook-row reading and the hook refusal counts in the report specified? [Completeness, Spec §User Story 3]

Review (lead-requested, 2026-12-19): CHK019, CHK023 and CHK024 failed on first read (genre scope missing from FR-002,
R3's set unnamed, bars not listed); the spec was fixed (FR-002 "in every genre", User Story 3.4 sets, FR-006a) and all
18 round-2 items are now met.
