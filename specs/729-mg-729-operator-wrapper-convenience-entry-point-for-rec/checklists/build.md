# Build Readiness Checklist: Operator wrapper

**Purpose**: Unit tests for the requirements of MG-729 (verbs, templates, exit codes, recording, validation, offline rules, tests)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is every verb listed with its options, the children it starts and its result? [Completeness, Spec §FR-001, plan.md Design]
- [x] CHK002 - Is every template id named with its argv pattern? [Completeness, Spec §FR-002, plan.md Templates]
- [x] CHK003 - Are the transcript record kinds and their required fields defined? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK004 - Is the plan document's content (steps, expected exits, pinned binaries) and its hash rule defined? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the documentation deliverable (op-cli.md) and the guide-table update required? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Is "expected exit codes" defined (source of the expected set per step)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "schema-invalid" defined by the schema keywords checked and the diagnostic form `field <name>`? [Clarity, Spec §FR-003]
- [x] CHK008 - Is "the R6-002 runner self-test" defined? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "build identity" for replay refusal defined? [Clarity, Spec §FR-007, plan.md Transcript]
- [x] CHK010 - Is "no process started" measurable (transcript child count unchanged)? [Measurability, Spec §SC-002]

## Requirement Consistency

- [x] CHK011 - Do the exit codes in FR-008, the clarifications (2 usage / 5 validation) and the edge cases (3 io, 7 refused) agree? [Consistency]
- [x] CHK012 - Is the at-most-4-children rule consistent with the one-at-a-time design? [Consistency, Spec §FR-002]
- [x] CHK013 - Is the file location (`studio.py op`) consistent with the guide's `op.py <verb>` wording? [Consistency, Spec §Ledger scope, operator-contract.md]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are failure flows defined for each verb (unknown session, existing session, no plan, missing binary)? [Coverage, Spec §Edge Cases, US2 scenario 6]
- [x] CHK015 - Is the no-retry / no-resend rule stated for failing steps? [Coverage, Spec §FR-006, US1 scenario 4]
- [x] CHK016 - Is tamper detection (deleted/edited record, changed stdout hash, other build) covered? [Coverage, Spec §US2 scenarios 3-4]

## Non-Functional Requirements

- [x] CHK017 - Are offline, no-consent, no-budget and no-provider-selection rules stated? [Non-Functional, Spec §FR-012]
- [x] CHK018 - Is the no-home-path rule for the transcript stated? [Privacy, Spec §Edge Cases]
- [x] CHK019 - Is a run-time bound for the smoke test stated? [Non-Functional, plan.md Performance Goals]

## Dependencies and Assumptions

- [x] CHK020 - Are later features (MG-737 chain, MG-740 replay, MG-752 new-experiment/freeze, evidence.py) named as out of scope? [Dependency, Spec §FR-004, Assumptions]
- [x] CHK021 - Is the test-language decision (CMake scripts) and its reason documented? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
