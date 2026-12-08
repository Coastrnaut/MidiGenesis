# Review Checklist: Migrate E34, E35, E36, E41, E46 and E65 to the CLI (MG-949)

**Purpose**: Requirement-quality review of the migration spec (equivalence, inputs, failure paths, studio keys,
constants, privacy and offline rules) before analyze and implement
**Created**: 2026-12-08
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means the reviewer found the requirement-quality criterion met in spec, plan or contracts; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Are the run files each entry must reproduce named per entry? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the oracle revision of the old side named with its full identity? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the failure-path cases required per entry (planted technical failure, not_estimable, not_run)? [Completeness, Spec §FR-008]
- [ ] CHK004 - Is the not_run case defined concretely? [Completeness, Spec §Clarifications]
- [ ] CHK005 - Are the contents of each equivalence record listed (inputs, classes, verdicts, keys, constants, path map, freeze)? [Completeness, Spec §FR-010]
- [ ] CHK006 - Are the overridable test-mode constants named per entry? [Completeness, Plan research X5]
- [ ] CHK007 - Are the studio commands and keys each analysis reads listed per entry? [Completeness, Contract]

## Requirement Clarity

- [ ] CHK008 - Is "identical" defined (byte-equal files, canonical JSON result, Track B tolerance only for float order)? [Clarity, Spec §FR-003]
- [ ] CHK009 - Is "the same studio calls" defined by program, configuration, argv, order and count? [Clarity, Spec §FR-001]
- [ ] CHK010 - Are the real dry-run bounds stated per entry with values? [Clarity, Spec §Clarifications]
- [ ] CHK011 - Is the required versus optional key rule stated with what happens on a missing key in each class? [Clarity, Spec §FR-007]
- [ ] CHK012 - Is the step-list size limit quantified? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK013 - Are the allowed input classes in FR-012 consistent with each entry's checklist row (E34 S/P, E35 S, E36 S, E41 S/I, E46 D/P, E65 D)? [Consistency, Spec §FR-012]
- [ ] CHK014 - Is E65's loop staying in the step list consistent with FR-001 and row O10? [Consistency, Plan research X3]
- [ ] CHK015 - Is the E46 timing rule consistent between FR-011, the clarifications and SC-002? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK016 - Are the success criteria measurable (counts, percentages, named tests)? [Measurability, Spec §SC-001..006]
- [ ] CHK017 - Does every user story have Given/When/Then acceptance scenarios? [Acceptance Criteria, Spec §User Stories]
- [ ] CHK018 - Is a failing-verdict guard required so a planted difference cannot pass? [Acceptance Criteria, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK019 - Are the MG-909 refusals (unlisted, other run, missing, hash mismatch, no listing) and call-log differences covered? [Coverage, Spec §Edge Cases]
- [ ] CHK020 - Are per-entry edge cases stated (E34 ten-failure upper bound, E35 crash vs timeout, E36 exit-5 verdicts, E41 path shortening, E46 zero medians, E65 refused realisation)? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Are override refusal in registered mode and rejection of an overridden registered result required? [Coverage, Spec §FR-005]

## Non-Functional Requirements (privacy, offline, safety)

- [ ] CHK022 - Is the offline rule stated (no network, mock arms only for E34 and E36, no paid calls)? [Non-Functional, Spec §FR-012]
- [ ] CHK023 - Is the no-peek rule stated (never registered mode, registered seeds, the holdout or its backup)? [Non-Functional, Spec §FR-012]
- [ ] CHK024 - Is the rule that S estimates are never written into reports stated? [Non-Functional, Plan §Constitution Check]
- [ ] CHK025 - Is the no-user-path rule for written paths stated (E41 counterexample paths)? [Non-Functional, Spec §Edge Cases]
- [ ] CHK026 - Is the frozen-registration rule stated with the freeze check outcome? [Non-Functional, Spec §FR-013]

## Dependencies and Assumptions

- [ ] CHK027 - Are the predecessors (MG-909, MG-907, MG-900) and the reused M1/M4 helpers named? [Dependency, Spec §Assumptions]
- [ ] CHK028 - Is the use of the R6-127 methods limited to those already validated (Wilson, rule of three; median not a method)? [Assumption, Spec §FR-006]
