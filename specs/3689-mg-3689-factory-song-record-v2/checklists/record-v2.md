# Record v2 Checklist: Factory song record v2

**Purpose**: Unit tests for the requirements of the mg.factory.song/2 contract (schema, study refusals, import honesty,
trace states, version 1 compatibility, privacy and no-send)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 - Are all new version 2 header fields named with their types and required/optional status? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK002 - Is every new refusal code listed with the condition that raises it and where (append, check, study check)? [Completeness, Spec §FR-004..§FR-009]
- [ ] CHK003 - Are the fields an imported result carries specified, including where the requested model comes from? [Completeness, Spec §FR-005]
- [ ] CHK004 - Are the three trace states and the event that resolves pending defined? [Completeness, Spec §FR-007]
- [ ] CHK005 - Is the output form of flags (check and show) specified, and their effect on the exit code? [Completeness, Spec §FR-008, contracts/cli.md]

## Requirement Clarity

- [ ] CHK006 - Is "served model" defined as the route-reported value, with an empty value counted as not reported? [Clarity, Spec §FR-004, Edge Cases]
- [ ] CHK007 - Is the relation of served_by to served_model unambiguous (when is it required)? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "gated" stated as a recorded claim with a reference rather than a verification? [Clarity, Spec §Clarifications, §FR-002]
- [ ] CHK009 - Is "latest chart event" defined for the trace pending rule? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK010 - Are the exit codes consistent between the spec, the contract and the existing record commands? [Consistency, Spec §FR-005, contracts/cli.md]
- [ ] CHK011 - Is the study rule set consistent between SC-004 and FR-004/FR-007/FR-008/FR-009? [Consistency]
- [ ] CHK012 - Do the route none rules agree between US3, FR-002 and FR-006? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Does each user story have Given/When/Then scenarios with a named code or observable field? [Acceptance Criteria]
- [ ] CHK014 - Are SC-001..SC-004 measurable with counts or percentages? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are mismatch cases of an import (mock flag, cell, order, reply hash, non-reply state, wrong schema) covered? [Coverage, Spec §FR-005, Edge Cases]
- [ ] CHK016 - Is the behaviour for a version 2 record with no result yet (planned, uncertain) defined for the served-model rule? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the post-step behaviour for a version 1 record with a trace file defined? [Edge Case, contracts/cli.md]

## Version 1 Compatibility

- [ ] CHK018 - Is it stated that version 1 validation, events, check output and fixtures stay byte-identical, and that version 1 still refuses conformance and route none? [Consistency, Spec §FR-001, US6]

## Privacy and No-Send

- [ ] CHK019 - Is the secret rule extended to the new fields, and is it stated that no send or download happens? [Non-Functional, Spec §FR-011]
- [ ] CHK020 - Is it stated that the import only reads a runner file and never calls the route again? [Assumption, Spec §Assumptions, research R1]

## Dependencies and Assumptions

- [ ] CHK021 - Are the predecessors (MG-3659, MG-3657, MG-3649, MG-3690) and the MG-3686 hash reference documented? [Dependency, Spec §Input, §FR-010]
- [ ] CHK022 - Is the decision to leave the parity re-judge on version 1 recorded as an assumption? [Assumption, Spec §Assumptions]
