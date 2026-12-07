# Requirements Review Checklist: Migrate E09, E11 and E10 to the CLI (MG-946)

**Purpose**: Unit tests for the requirements of the E09/E11/E10 migration: equivalence and no-peek, condition 10 and
5, row O10, B1/B2, the pinned behaviours, the C28/C29 dependency and prompt_attributes guard, the failing-verdict
guard, offline and privacy rules, named evidence.
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [x] CHK001 - Are the allowed input classes stated per entry (E09 S, E11 S, E10 D, plus P) and are the concrete stand-in inputs, counts and seeds named? [Completeness, Spec §FR-017, Clarifications]
- [x] CHK002 - Is every old call of each entry listed with the argv, order and count that must be kept (E09 rank and metrics, E11 adherence and four rank calls, E10 legacy and adherence)? [Completeness, Spec §FR-002, §FR-004, §FR-009]
- [x] CHK003 - Are the new `entry step` calls (E11 pools, E10 campaigns) named, and is the call-log check's report of extra, missing, reordered and changed calls required? [Completeness, Spec §FR-008, §FR-012, contracts]
- [x] CHK004 - Are all registered constants of each entry enumerated for the `describe` single source? [Completeness, Spec §FR-014]
- [x] CHK005 - Are each entry's run files that must be byte-identical named (E09 per-metric.json, E11 result.json, E10 campaigns, cells.json, raw.json, result.json)? [Completeness, Spec §FR-003, §FR-005, §FR-010, contracts]
- [x] CHK006 - Are the three failure-path cases (technical failure, not_estimable, not_run) defined per entry? [Completeness, Spec §SC-003, Clarifications]
- [x] CHK007 - Are the evidence logs named: the three equivalence reports with their contents and the nine CTest names? [Completeness, Spec §FR-018, §FR-024]

## Requirement Clarity

- [x] CHK008 - Is "required" versus "optional" key defined from the emitter with a src file:line citation, with exit 5 and a diagnostic naming the key and file? [Clarity, Spec §FR-020, contracts]
- [x] CHK009 - Is it stated that a required-key failure in a run of record is a fix-and-rerun and never an exclusion? [Clarity, Spec §FR-020]
- [x] CHK010 - Is the condition 5 rule for old raises stated with a named planted case per entry? [Clarity, Spec §FR-021, Edge Cases]
- [x] CHK011 - Is each oracle revision defined unambiguously, including E11's revision containing C28 and C29? [Clarity, Clarifications, Spec §FR-018]
- [x] CHK012 - Is the "same overrides on both sides" mechanism defined without editing the old scripts, with the overridable constants per entry? [Clarity, Clarifications]
- [x] CHK013 - Is "50-120 lines with no scoring, statistics, census, classification or configuration-building code" measurable, and are the allowed file copies named? [Clarity, Spec §FR-001, §SC-001]
- [x] CHK014 - Is the C29 rule stated precisely (missing `objectives` key a technical failure, empty list reported as is) and is the C28 pool form described (own seed per candidate, non-compiling file reported and excluded, ties to lowest seed)? [Clarity, Spec §FR-004, §FR-005]

## Requirement Consistency

- [x] CHK015 - Do the plan's no-`studio stats` decision and row O10 agree? [Consistency, research Z8, Spec §FR-012]
- [x] CHK016 - Are the failing-verdict CTest names consistent across spec, quickstart and the shared MG-945 design? [Consistency, Spec §FR-022, §FR-024]
- [x] CHK017 - Is E11's discordant count treated consistently (0 by construction, reported descriptively, rule unchanged) across spec and research? [Consistency, Spec Edge Cases, §FR-005, research Z2]
- [x] CHK018 - Are the overridable constants the same in the clarifications and the contract's describe section? [Consistency, Clarifications, contracts]

## Acceptance Criteria Quality

- [x] CHK019 - Are success criteria countable (0 different fields, 3 of 3 failure paths, 5 of 5 refusals, 2 of 2 overrides, 1 of 1 missing-key and raise cases, budgets 24/24/24/1, 0 prompt_attributes mentions)? [Measurability, Spec §SC-002..SC-005]
- [x] CHK020 - Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec User Stories 1-4]
- [x] CHK021 - Is the failing-verdict guard defined so a failed verdict cannot pass silently, with a planted failing case? [Acceptance Criteria, Spec §FR-022]

## Scenario and Edge Case Coverage

- [x] CHK022 - Are timeout, crash, missing-output and no-job-result exclusion texts specified per entry as the old scripts wrote them? [Coverage, Edge Cases]
- [x] CHK023 - Are E09's no-score, too-few-briefs and no-variance cases, E11's empty or non-list order and adherence without envelope, and E10's unknown cell, complete-case drop, fewer than 2 complete songs, no non-zero difference and generations mismatch addressed? [Edge Case, Edge Cases]
- [x] CHK024 - Is each pinned behaviour given its own test requirement (E09 seed list handling, E11 four rankers over each pool, E10 random-search arm budget equality)? [Coverage, Spec §FR-011, §FR-016, US1-US3]
- [x] CHK025 - Is the paper-figures path (present, absent, differing) covered for E11? [Coverage, Spec §FR-007, US2]

## Non-Functional, Privacy and Offline

- [x] CHK026 - Are "no provider or paid call" and the Qt-free core rule stated? [Non-Functional, Spec §FR-025]
- [x] CHK027 - Is it stated that the holdout, its backup and the sealed briefs are never read, that searches prune out/r6-holdout first, and that prompt_attributes.json is never opened by E11? [Privacy, Edge Cases, Spec §FR-006]
- [x] CHK028 - Is it stated that estimates on S or D inputs are never written into a summary, message or report? [No-peek, Spec §FR-017]
- [x] CHK029 - Is it stated that no registered entry runs on registered inputs and never in registered mode, and is the exclusion of class I for E10 explained? [No-peek, Spec §FR-017, Clarifications]
- [x] CHK030 - Are frozen artefacts required byte-unchanged with `freeze --check`? [Completeness, Spec §FR-023]

## Dependencies and Assumptions

- [x] CHK031 - Are the predecessor features (MG-907, MG-909, MG-899..902, MG-904 if present, M1 entry files) and the C28/C29 wait rule (E11 only) listed? [Dependency, Assumptions, Clarifications]
- [x] CHK032 - Is B1 complete: overrides only in test mode, written into result and manifest, refused in registered mode, rejected by the registered result check, one planted case each? [Completeness, Spec §FR-015]
- [x] CHK033 - Is B2 stated: the old test's diff changes only the load path to the exported oracle, and new tests cover each pinned behaviour and moved assertion? [Completeness, Spec §FR-016]
- [x] CHK034 - Is condition 9 covered: real captures on D/S inputs and a key-presence test? [Completeness, Spec §FR-019]

## Notes

- Review pass 1 (2026-12-07): 34 met as written against spec, clarifications, research Z1-Z9 and the contract
  (each item traced to the cited section). 34/34 ticked.

- `/speckit-implement` reads checklist state; it does not modify markers.
