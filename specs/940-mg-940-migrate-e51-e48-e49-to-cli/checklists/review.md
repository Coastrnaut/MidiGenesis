# Requirements Review Checklist: Migrate E51, E48 and E49 to the CLI (MG-940)

**Purpose**: Unit tests for the requirements of the E51/E48/E49 migration: equivalence and no-peek, condition 10 and 5,
row O10, B1/B2, the failing-verdict guard, offline and privacy rules, named evidence.
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [x] CHK001 - Are the allowed input classes stated per entry (E51 D, E48 S, E49 S, plus P) and are the concrete stand-in inputs named? [Completeness, Spec §FR-015, Clarifications]
- [x] CHK002 - Is every old studio call of each entry listed with the argv, order and count that must be kept? [Completeness, Spec §FR-002, §FR-005, §FR-008]
- [x] CHK003 - Is every new declared call named (E51 fixture generation) and is the call-log check's report of extra, missing, reordered and changed calls required? [Completeness, Spec §FR-010]
- [x] CHK004 - Are all registered constants of each entry enumerated for the `describe` single source? [Completeness, Spec §FR-012]
- [x] CHK005 - Are each entry's run files that must be byte-identical named? [Completeness, Spec §FR-004, §FR-006, §FR-009, contracts]
- [x] CHK006 - Are the three failure-path cases (technical failure, not_estimable, not_run) defined per entry? [Completeness, Spec §SC-003, Clarifications]
- [x] CHK007 - Are the evidence logs named: the three equivalence reports with their contents and the six CTest names? [Completeness, Spec §FR-016, §FR-022]

## Requirement Clarity

- [x] CHK008 - Is "required" versus "optional" key defined from the emitter with a src file:line citation, with the exit code and diagnostic for a missing required key? [Clarity, Spec §FR-018]
- [x] CHK009 - Is it stated that a required-key failure in a run of record is a fix-and-rerun and never an exclusion? [Clarity, Spec §FR-018]
- [x] CHK010 - Is the condition 5 rule for old raises (unit class kept, crash never becomes exclusion and vice versa) stated with a planted case per entry? [Clarity, Spec §FR-019, Edge Cases]
- [x] CHK011 - Is the oracle revision defined unambiguously (merge-base before the first rewrite commit, named in each report)? [Clarity, Clarifications]
- [x] CHK012 - Is the "same overrides on both sides" mechanism defined without editing the old scripts? [Clarity, Clarifications, Spec §FR-015]
- [x] CHK013 - Is "50-120 lines with no scoring, statistics, census or classification code" measurable, and are the allowed text-preparation helpers (E48) named? [Clarity, Spec §FR-001, §SC-001, research W5]

## Requirement Consistency

- [x] CHK014 - Is keeping E51's local kappa formula consistent between the spec (FR-004) and the plan (no substitution of the validated kappa)? [Consistency, Spec §FR-004, research W4]
- [x] CHK015 - Do the plan's no-`studio stats` decision and row O10 agree (no new call added for statistics)? [Consistency, research W9, Spec §FR-010]
- [x] CHK016 - Are the failing-verdict CTest names consistent across spec, research and quickstart? [Consistency, Spec §FR-020, §FR-022, research W8]
- [x] CHK017 - Is the theory reference's status (stays Python, unchanged) consistent across spec, assumptions and plan? [Consistency, Spec §FR-003, Assumptions, research W2]

## Acceptance Criteria Quality

- [x] CHK018 - Are success criteria countable (0 different fields, 3 of 3 failure paths, 5 of 5 refusals, 2 of 2 override cases, 1 of 1 missing-key and raise cases)? [Measurability, Spec §SC-002..SC-004]
- [x] CHK019 - Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec User Stories 1-4]
- [x] CHK020 - Is the failing-verdict guard defined so a failed verdict cannot pass silently (OK line only on ok or a failure pattern) with a planted failing case? [Acceptance Criteria, Spec §FR-020]

## Scenario and Edge Case Coverage

- [x] CHK021 - Are refusal, timeout and crash exclusion texts specified per entry as the old scripts wrote them? [Coverage, Edge Cases]
- [x] CHK022 - Are E51's family refusal, no-MGL and null interval cases, E48's missing corpus and unmatched fact cases, and E49's not-loadable document, zero-case reply and mode-specific keys addressed? [Edge Case, Edge Cases]
- [x] CHK023 - Are the adaptive decisions (E48 stage 2 on stage 1 pass, E49 successive seeds) assigned to the step list with the C++ computing? [Coverage, Spec §FR-008, research W5, W6]
- [x] CHK024 - Is the pinned behaviour of each checklist row given its own test requirement (E51 two dev-label defects, E48 splitter and labels, E49 mutant classes)? [Coverage, Spec §FR-014]

## Non-Functional, Privacy and Offline

- [x] CHK025 - Are "no provider or paid call", the mock arm label and the Qt-free core rule stated? [Non-Functional, Spec §FR-023]
- [x] CHK026 - Is it stated that the holdout, its backup and the sealed briefs are never read and that searches prune out/r6-holdout first? [Privacy, Edge Cases, plan Constraints]
- [x] CHK027 - Is it stated that estimates on S inputs are never written into a summary, message or report? [No-peek, Spec §FR-015]
- [x] CHK028 - Is it stated that no registered entry runs on registered inputs and never in registered mode? [No-peek, Spec §FR-015, Edge Cases]
- [x] CHK029 - Are frozen artefacts (entry text, claim-table rules, multiplicity registry, decision rules, pre-run rows) required byte-unchanged with `freeze --check`? [Completeness, Spec §FR-021]

## Dependencies and Assumptions

- [x] CHK030 - Are the predecessor features (MG-907, MG-909, MG-924..927, MG-900..902, M1 entry files) listed with the wait rule? [Dependency, Assumptions]
- [x] CHK031 - Is B1 complete: overrides only in test mode, `overrides` written into result and manifest, refused in registered mode, rejected by the registered result check, one planted case each? [Completeness, Spec §FR-013]
- [x] CHK032 - Is B2 stated: the old test's diff changes only the load path to the exported oracle, and new tests cover each pinned behaviour and moved assertion? [Completeness, Spec §FR-014]
- [x] CHK033 - Is condition 9 covered: real-studio captures on D/S inputs and a key-presence test? [Completeness, Spec §FR-017]

## Notes

- Review pass 1 (2026-12-07): 30 met as written; CHK007/CHK016 fixed by naming the three failing-verdict CTests in
  FR-022; CHK013 fixed by naming the allowed argv-text helpers in FR-001; CHK021 fixed by listing every E48 exclusion
  text in Edge Cases. 33/33 ticked.
- `/speckit-implement` reads checklist state; it does not modify markers.
