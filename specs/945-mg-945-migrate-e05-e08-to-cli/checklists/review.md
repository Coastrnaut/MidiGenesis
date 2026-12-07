# Requirements Review Checklist: Migrate E05 and E08 to the CLI (MG-945)

**Purpose**: Unit tests for the requirements of the E05/E08 migration: equivalence and no-peek, condition 10 and 5,
row O10, B1/B2, the pinned behaviours, E08 replay and clock, the failing-verdict guard, offline and privacy rules,
named evidence.
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [x] CHK001 - Are the allowed input classes stated per entry (E05 S, E08 S, plus P) and are the concrete stand-in inputs, counts and seeds named? [Completeness, Spec §FR-015, Clarifications]
- [x] CHK002 - Is every old studio call of each entry listed with the argv, order, count and (E08) timeout that must be kept? [Completeness, Spec §FR-003, §FR-006]
- [x] CHK003 - Are the new `entry step` calls (E05 items, E08 calibration and history scripts) named, and is the call-log check's report of extra, missing, reordered and changed calls required? [Completeness, Spec §FR-002, §FR-005, §FR-010, contracts]
- [x] CHK004 - Are all registered constants of each entry enumerated for the `describe` single source, including the runner attribute `RAW_TABLE_NOT_REPRESENTABLE`? [Completeness, Spec §FR-012]
- [x] CHK005 - Are each entry's run files that must be byte-identical named (E05 item files, items.json, per-class.json, result.json; E08 histories.json, result.json)? [Completeness, Spec §FR-004, §FR-008, contracts]
- [x] CHK006 - Are the three failure-path cases (technical failure, not_estimable, not_run) defined per entry? [Completeness, Spec §SC-003, Clarifications]
- [x] CHK007 - Are the evidence logs named: the two equivalence reports with their contents and the six CTest names? [Completeness, Spec §FR-016, §FR-022]

## Requirement Clarity

- [x] CHK008 - Is "required" versus "optional" key defined from the emitter with a src file:line citation, with exit 5 and a diagnostic naming the key and file for a missing required key? [Clarity, Spec §FR-018, contracts]
- [x] CHK009 - Is it stated that a required-key failure in a run of record is a fix-and-rerun and never an exclusion? [Clarity, Spec §FR-018]
- [x] CHK010 - Is the condition 5 rule for old raises stated with a named planted case per entry (E05 class applying to no song, E08 import with no binaries)? [Clarity, Spec §FR-019, Edge Cases]
- [x] CHK011 - Is the oracle revision defined unambiguously (merge-base before the first rewrite commit, named in each report)? [Clarity, Clarifications]
- [x] CHK012 - Is the "same overrides on both sides" mechanism defined without editing the old scripts, including E05's inline seed formula and the listed-seed rule? [Clarity, Clarifications]
- [x] CHK013 - Is "50-120 lines with no generator, scoring, statistics, census or classification code" measurable? [Clarity, Spec §FR-001, §SC-001]
- [x] CHK014 - Is the E08 timing comparison defined (deterministic clock on the simulated store; replay of recorded replies, timeouts and clock readings on the real run) so timing fields are compared, not waived? [Clarity, Clarifications, research Y5, Y6]

## Requirement Consistency

- [x] CHK015 - Do the plan's no-`studio stats` decision and row O10 agree (no call added for statistics)? [Consistency, research Y9, Spec §FR-010]
- [x] CHK016 - Are the failing-verdict CTest names consistent across spec, research and quickstart? [Consistency, Spec §FR-020, §FR-022, research Y8]
- [x] CHK017 - Is the E08 loop's placement (Python step list) consistent with the analysis owning scripts, moments and classification (spec, research, contract)? [Consistency, Spec §FR-006..FR-008, research Y4, Y5]
- [x] CHK018 - Are the overridable constants the same in the clarifications, FR-012 and the contract's describe section? [Consistency, Clarifications, Spec §FR-012, contracts]

## Acceptance Criteria Quality

- [x] CHK019 - Are success criteria countable (0 different fields, 3 of 3 failure paths, 5 of 5 refusals, 2 of 2 override cases, 1 of 1 missing-key and raise cases, 18 of 18 generator classes, 0 resent calls)? [Measurability, Spec §SC-002..SC-005]
- [x] CHK020 - Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec User Stories 1-3]
- [x] CHK021 - Is the failing-verdict guard defined so a failed verdict cannot pass silently (OK line only on ok plus a failure pattern) with a planted failing case? [Acceptance Criteria, Spec §FR-020]

## Scenario and Edge Case Coverage

- [x] CHK022 - Are timeout, crash and refusal exclusion texts specified per entry as the old scripts wrote them? [Coverage, Edge Cases]
- [x] CHK023 - Are E05's internal reject, invisible patch and no-observed-invalid cases, and E08's missed kill, never-reopened, refused merge and calibration-incomplete cases addressed? [Edge Case, Edge Cases, Spec US1, US2]
- [x] CHK024 - Is each pinned behaviour of the checklist row given its own test requirement (E05 class list and generator; E08 kill points and no-resend on recovery)? [Coverage, Spec §FR-002, §FR-005, §FR-009, §FR-014]
- [x] CHK025 - Is the exact binomial behaviour at the registered n (len(seen) <= 1000, near the exact limit) kept as registered with a pinned check? [Coverage, Spec §FR-024, Edge Cases]

## Non-Functional, Privacy and Offline

- [x] CHK026 - Are "no provider or paid call" and the Qt-free core rule stated? [Non-Functional, Spec §FR-023]
- [x] CHK027 - Is it stated that the holdout, its backup and the sealed briefs are never read and that searches prune out/r6-holdout first? [Privacy, Edge Cases, plan Constraints]
- [x] CHK028 - Is it stated that estimates on S inputs are never written into a summary, message or report? [No-peek, Spec §FR-015]
- [x] CHK029 - Is it stated that no registered entry runs on registered inputs and never in registered mode, and is the E05 generator identity check on registered seed formulas bounded to input construction without studio calls or estimates? [No-peek, Spec §FR-015, Edge Cases, research Y1]
- [x] CHK030 - Are frozen artefacts required byte-unchanged with `freeze --check`? [Completeness, Spec §FR-021]

## Dependencies and Assumptions

- [x] CHK031 - Are the predecessor features (MG-907, MG-909, MG-900, M1 entry files) listed with the wait rule? [Dependency, Assumptions]
- [x] CHK032 - Is B1 complete: overrides only in test mode, `overrides` written into result and manifest, refused in registered mode, rejected by the registered result check, one planted case each? [Completeness, Spec §FR-013]
- [x] CHK033 - Is B2 stated: the old test's diff changes only the load path to the exported oracle, and new tests cover each pinned behaviour and moved assertion? [Completeness, Spec §FR-014]
- [x] CHK034 - Is condition 9 covered: real-studio captures on D/S inputs and a key-presence test? [Completeness, Spec §FR-017]

## Notes

- Review pass 1 (2026-12-07): 33 met as written; CHK029 fixed by stating in FR-015 that the E05 generator identity
  test on the registered seed formula is input construction only (no studio call, no estimate). 34/34 ticked.

- `/speckit-implement` reads checklist state; it does not modify markers.
