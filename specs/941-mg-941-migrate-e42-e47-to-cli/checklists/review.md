# Requirements Review Checklist: Migrate E42 and E47 to the CLI (MG-941)

**Purpose**: Unit tests for the requirements of the E42/E47 migration: equivalence and no-peek (E42 class I plus P),
condition 10 and 5, row O10, B1/B2, the failing-verdict guard, offline and mock labelling, holdout pruning, named
evidence.
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [x] CHK001 - Are the allowed classes stated per entry (E42 I plus P, E47 D plus P) with the concrete stand-in inputs named? [Completeness, Spec §FR-011, Clarifications]
- [x] CHK002 - Is every old studio call of each entry listed with argv, order and count, including E42's mock setup calls? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK003 - Is it stated that no call is added to either entry and that the call-log check reports deviations? [Completeness, Spec §FR-006]
- [x] CHK004 - Are all registered constants enumerated for `describe`? [Completeness, Spec §FR-008]
- [x] CHK005 - Are the byte-identical run files named per entry (E42 result, pairs, agreement; E47 result, raw)? [Completeness, Spec §FR-003, §FR-005, contracts]
- [x] CHK006 - Are the evidence logs named: equivalence/e42.md and e47.md with their contents, and the four CTests plus two guard tests? [Completeness, Spec §FR-012, §FR-018]

## Requirement Clarity

- [x] CHK007 - Is the class I restriction for E42 explicit (parse records only; no rate, interval or outcome on registered briefs)? [Clarity, Spec §FR-011, Story 1 scenario 4]
- [x] CHK008 - Is the E42 P use (planted replies keyed to the frozen targets) defined, flagged for research's check at merge, with the deviation rule if rejected? [Clarity, Clarifications]
- [x] CHK009 - Is the required versus optional key rule defined from the emitter with file:line, exit 5 and the run-of-record fix-and-rerun rule? [Clarity, Spec §FR-014]
- [x] CHK010 - Is condition 5 (raise keeps its unit class) stated with one planted case per entry? [Clarity, Spec §FR-015, Edge Cases]
- [x] CHK011 - Are the outcome rules of both entries stated with thresholds and reason texts? [Clarity, Spec §FR-003, §FR-005]
- [x] CHK012 - Are dry-run bounds the same on both sides and defined (E42 RESAMPLES, E47 SONGS and RESAMPLES)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK013 - Is the in-process plan-fields decision consistent with the path-map row and with row O10? [Consistency, Clarifications, research X1]
- [x] CHK014 - Is the plan's mention of critique-set for E47 reconciled with the old script's calls? [Consistency, research X6]
- [x] CHK015 - Are the failing-verdict guard test names consistent across spec, quickstart and plan? [Consistency, Spec §FR-016, quickstart]

## Acceptance Criteria Quality

- [x] CHK016 - Are success criteria countable (0 different fields, 3 of 3 failure paths, 5 of 5 refusals, 2 of 2 override cases, 1 of 1 missing-key and raise cases)? [Measurability, Spec §SC-002..SC-004]
- [x] CHK017 - Does every story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec User Stories 1-3]
- [x] CHK018 - Is the guard defined so a failed verdict cannot pass silently, with a planted failing case per entry? [Acceptance Criteria, Spec §FR-016]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are E42's exclusion, parse-failure, excluded-original and empty-cluster cases and E47's refused song, unscored pair, null interval and empty arm cases addressed? [Edge Case, Edge Cases]
- [x] CHK020 - Is E47's fallback (sign test) branch specified? [Coverage, Story 2 scenario 4, Spec §FR-005]
- [x] CHK021 - Are pinned behaviours given their own tests (E42 agreement unit = brief; E47 random-locator baseline)? [Coverage, Spec §FR-010]
- [x] CHK022 - Is the not_run failure path defined? [Coverage, Clarifications]

## Non-Functional, Privacy and Offline

- [x] CHK023 - Are "no provider or paid call", mock labelling (never a model result) and the Qt-free rule stated? [Non-Functional, Spec §FR-019]
- [x] CHK024 - Is it stated that the holdout, its backup and the sealed briefs are never read and that searches prune out/r6-holdout first? [Privacy, Edge Cases, plan Constraints]
- [x] CHK025 - Is it stated that no registered entry runs on registered inputs to produce a statistic, and never in registered mode? [No-peek, Spec §FR-011, Edge Cases]
- [x] CHK026 - Are frozen artefacts and the pinned frozen-mapping.json required byte-unchanged, with `freeze --check`? [Completeness, Spec §FR-010, §FR-017]

## Dependencies and Assumptions

- [x] CHK027 - Are the predecessor features listed with the wait rule (M1 shared entry files)? [Dependency, Assumptions]
- [x] CHK028 - Is B1 complete (test mode only, `overrides` in result and manifest, refused in registered mode, rejected by the registered check, planted cases)? [Completeness, Spec §FR-009]
- [x] CHK029 - Is B2 stated (old test diff = load path only; new tests per pinned behaviour and moved assertion)? [Completeness, Spec §FR-010]
- [x] CHK030 - Is condition 9 covered (real-studio captures on D inputs and a key-presence test)? [Completeness, Spec §FR-013]

## Notes

- Review pass 1 (2026-12-07): 29 met as written; CHK001 fixed by naming the E47 development songs and their source
  folder in FR-011. 30/30 ticked.
- `/speckit-implement` reads checklist state; it does not modify markers.
