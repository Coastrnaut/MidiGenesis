# Review Checklist: Migrate E39 and E32 to the CLI with their equivalence proofs (MG-942)

**Purpose**: Requirements-quality review of the equivalence, pinned-behaviour, failure-path, no-peek and safety
requirements before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are all ten common conditions of the equivalence checklist traced to at least one requirement? [Completeness, Spec §FR-011, §FR-012, §FR-015..018]
- [x] CHK002 - Is row O10 (same calls, recorded files listed with sha256, refusal records, extra/reordered call reported) required for E32 and stated as an empty call plan for E39? [Completeness, Spec §FR-010, Clarifications]
- [x] CHK003 - Is section 5.5 (fixtures only from D, S, P or I intermediates; refusal of recorded files without a same-run manifest) required? [Completeness, Spec §FR-010, §FR-015]
- [x] CHK004 - Are B1 requirements complete: single constant source via describe, overridable names listed, overrides written to result and manifest, registered-mode refusal and result-check rejection? [Completeness, Spec §FR-013, Clarifications]
- [x] CHK005 - Is B2 (old test load-path-only diff to the --old-rev export) required for both old tests? [Completeness, Spec §FR-014]
- [x] CHK006 - Are every pinned behaviour of the E39 row (raw.json with sha in raw_tables, 216-or-512 rule, 8-of-17 coverage) and of the E32 row (threshold frozen on one fold, tested on the other) required with their own tests? [Completeness, Spec §FR-003..005, §FR-007, §FR-017]
- [x] CHK007 - Are all 19 E39 T3 assertions (including missing raw table giving mixed and the fragile/robust controls) required to keep exact constants and texts? [Completeness, Spec §FR-017]
- [x] CHK008 - Is the equivalence report content (inputs and classes, per-field verdicts, constants census, silent-default census, failure-path records, path-map proposals) fully listed? [Completeness, Spec §FR-016]

## Requirement Clarity

- [x] CHK009 - Is "8-of-17 coverage" defined with its source (which primaries are representable, which are not covered and why)? [Clarity, Spec §FR-004]
- [x] CHK010 - Is the "216-or-512 specification rule" stated precisely (full enumeration of 216, stratified sample of 512 above 512, seed)? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK011 - Is the C29 relationship unambiguous (computation unchanged; the test asserts the exact count; what happens if C29 is not on main)? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK012 - Is "within tolerance" tied to a named tolerance source and are the exactly-equal fields listed? [Clarity, Clarifications]
- [x] CHK013 - Are required vs optional key classes defined by the emitter with a file:line citation rather than by migrator choice? [Clarity, Spec §FR-011]
- [x] CHK014 - Is the only numeric routine allowed in the entry (E32 t-interval bisection) named, with every other method sourced from the stats port? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK015 - Are the input classes consistent between the spec stories, FR-015 and the checklist rows (E39 S only; E32 D and P)? [Consistency, Spec §US2, §FR-015]
- [x] CHK016 - Is the route-stage call consistent with FR-010's "same calls" rule (the route stage is an analysis call, not a studio call)? [Consistency, Spec §FR-010, Clarifications]
- [x] CHK017 - Do the overridable constants in Clarifications agree with the describe lists in User Story 3? [Consistency, Spec §US3, Clarifications]

## Acceptance Criteria Quality

- [x] CHK018 - Are SC-001..SC-006 measurable with counts or percentages and free of implementation terms? [Measurability, Spec §SC-001..006]
- [x] CHK019 - Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §US1..3]

## Scenario and Edge Case Coverage

- [x] CHK020 - Are failure paths defined per entry (one technical failure, one not_estimable, one not_run) with the condition 5 unit class? [Coverage, Spec §US2, §FR-012]
- [x] CHK021 - Is the McNemar-overflow refusal (oracle raises, port exits with oracle_error, runner record "analysis_error: OverflowError") specified? [Edge Case, Spec Edge Cases, §FR-012]
- [x] CHK022 - Are the E39 edge cases (void control, sign zero, not-representable source, missing family table, too few clusters) specified with old texts kept? [Edge Case, Spec Edge Cases]
- [x] CHK023 - Are the E32 edge cases (route missing, planting refused, calibration impossible, fewer than two songs, equal recalls, t test without p, related pairs) specified? [Edge Case, Spec Edge Cases]
- [x] CHK024 - Is a planted failing-verdict case required for every verdict CTest, with OK printed only on ok or FAIL_REGULAR_EXPRESSION? [Coverage, Spec §FR-017, §US3]

## Non-Functional, Safety and No-Peek

- [x] CHK025 - Are no-peek rules explicit: never registered entries on registered inputs, never out/r6-holdout, its backup or sealed briefs, and pruning out/r6-holdout before any search? [Safety, Spec §FR-015, quickstart]
- [x] CHK026 - Are offline and cost rules explicit (no provider or paid call; mg_core Qt-free)? [Safety, Spec §FR-018]
- [x] CHK027 - Are privacy and attribution rules explicit (no home paths, no attribution lines in committed files; S-input estimates never written into reports)? [Privacy, Spec §FR-015, §FR-018]
- [x] CHK028 - Is a time bound stated for the analysis and tests? [Non-Functional, Clarifications, Plan Technical Context]

## Dependencies and Assumptions

- [x] CHK029 - Are predecessors (G1, G7a, G7b, G6, G4 and M1's entry framework) and the fallback when one is missing documented? [Dependency, Spec Assumptions]
- [x] CHK030 - Is the frozen-text rule (entry text, claim-table rules, registry, decision-rules.md, pre-run rows byte-unchanged, freeze --check) stated? [Dependency, Spec §FR-018]
