# Build Checklist: Parameter integrity: density, energy and integer checks

**Purpose**: Requirement-quality review (merge gate) for MG-653 (R6-015), domain set `build`
**Created**: 2026-12-04
**Audience**: autonomous feature agent and the lead at merge; scope per preamble P2

> `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [ ] CHK001 Does every behaviour named in FR-001..FR-011 have at least one Given/When/Then acceptance scenario? [Completeness, Spec §User Scenarios]
- [ ] CHK002 Are negative scenarios specified for malformed, empty, non-finite and duplicate CLI values? [Completeness, Spec §US3, Edge Cases]
- [ ] CHK003 Are negative scenarios specified for the `velocity` parameter outside its range? [Completeness, Spec §US2]
- [ ] CHK004 Is the behaviour under `--strict` specified for every warning code (rounding and no-effect)? [Completeness, Spec §FR-007, FR-009]
- [ ] CHK005 Is the content of the parameter record (fields, actions, order) fully specified? [Completeness, Spec §US5, Key Entities]
- [ ] CHK006 Are the affected engines enumerated explicitly rather than described generically? [Completeness, Spec §Context]

## Requirement Clarity

- [ ] CHK007 Is "dead zone" defined measurably (adjacent grid levels with identical output) with the grid stated? [Clarity, Spec §FR-001]
- [ ] CHK008 Is "rounding" defined unambiguously (direction, which parameters act on whole numbers only)? [Clarity, Spec §FR-007, Assumptions]
- [ ] CHK009 Is "no effect" defined against an explicit comparison baseline? [Clarity, Spec §FR-009]
- [ ] CHK010 Are the success criteria quantified with counts (pairs, engines, cases)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 Is "monotone in loudness" stated with a measurable quantity? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK012 Do the requirements agree with clarification Q1 (warning plus rounding, recorded in the manifest, `--strict` error)? [Consistency, Spec §Clarifications, FR-007, FR-010]
- [ ] CHK013 Do the requirements agree with clarification Q2 (versioned fixture hash change for energy) and the plan's pivot assumption A2? [Consistency, Spec §FR-003, Plan §Assumptions]
- [ ] CHK014 Are the warning codes and messages identical in spec, plan and the CLI contract? [Consistency, Plan §D3, contracts/cli-param-integrity.md]
- [ ] CHK015 Is the file-list deviation from the prompt recorded with its reason so spec, plan and deliverables do not conflict? [Consistency, Plan §Assumptions A3, Known issues]

## Error and Exit-code Semantics

- [ ] CHK016 Does every failure path map to an existing exit code (2 usage, 3 I/O, 5 validation) with no new code introduced? [Spec §FR-011, contracts]
- [ ] CHK017 Is it specified that warnings never change a 0 exit outside `--strict` rounding? [Spec §FR-011, US4]
- [ ] CHK018 Is it specified that nothing (MIDI file, record) is written when `--strict` refuses? [Spec §US3 scenario 2]

## Traceability

- [ ] CHK019 Does every acceptance scenario map to one of the named tests `core.r6_energy_response` or `cli.r6_param_integrity`? [Traceability, Spec §Independent Test lines]
- [ ] CHK020 Is the evidence file for each named test identified (transcript, logs under `.autonomy/evidence/MG-653/`)? [Traceability, Plan §D4, quickstart]
- [ ] CHK021 Are the existing tests whose expectations change (drum energy description step, re-pinned goldens) named? [Traceability, Plan §D4, Assumptions A2]

## Constraints

- [ ] CHK022 Is the Qt-free core constraint stated for the engine change and the CLI link rule (`midigenesis` links only the core)? [Constraint, Spec §FR-013, Plan §Constitution Check]
- [ ] CHK023 Is offline operation with zero outbound connections and 0 USD stated? [Constraint, Spec §Clarifications Q3, FR-013]
- [ ] CHK024 Is it stated that records and evidence hold no paths, credentials or personal data? [Privacy, Spec §FR-013, data-model.md]
- [ ] CHK025 Is determinism of the record (no timestamps) specified? [Constraint, Spec §US5 scenario 2]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
