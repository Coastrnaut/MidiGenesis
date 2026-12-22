# Cost Records Requirements Checklist: Per-request cost records of a paid run (MG-1337)

**Purpose**: Unit tests for the requirements of the cost records (fixed-point arithmetic, token origin labels, charge
rule states, per-task denominator, per-key reconciliation, privacy and offline, old route, no resend or switch)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Clarity

- [ ] CHK001 Is the rounding of every amount stated (which step rounds, in which direction, how often) so two readers compute the same micro-USD figure? [Clarity, Spec §FR-004]
- [ ] CHK002 Is the uncached-equivalent defined by an explicit formula naming which token classes and which rates it uses? [Clarity, Spec §FR-005, §FR-006]
- [ ] CHK003 Is "booked" defined for every outcome, including refused, released and unresolved requests? [Clarity, Spec §Clarifications]
- [ ] CHK004 Is the conversion of the existing decimal prices into the fixed-point tariff specified, with what happens when a price cannot be converted exactly? [Clarity, Gap]

## Requirement Completeness

- [ ] CHK005 Are all charge outcomes (charged with reported usage, charged at worst case, held unresolved, released, unpriced, refused unsent) listed with the condition that selects each? [Completeness, Spec §FR-007]
- [ ] CHK006 Is the origin label rule stated for every token class, including reasoning tokens and the 1-hour cache-write share? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK007 Are the record fields that identify a request (request, task, role, key, lane, attempt, model, mock) all required and defined? [Completeness, Spec §FR-001]
- [ ] CHK008 Is it specified how the operator reads the per-task and per-key results after a run (which output, when it is written)? [Completeness, Gap]
- [ ] CHK009 Is the starting point of the per-key comparison defined, so spend from earlier runs is not counted as a difference? [Completeness, Gap]

## Requirement Consistency

- [ ] CHK010 Is the charge rule of the key ring and of the validation budget the same rule in the spec, the research and the contract, including for truncated answers? [Consistency, Spec §FR-007]
- [ ] CHK011 Does the per-task denominator rule (attempted tasks, refused and failed included) agree between the user story, FR-008 and the clarification on rounding? [Consistency, Spec §US2, §FR-008]
- [ ] CHK012 Are the tariff and price source the same as MG-1336's, with no second tariff definition? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are the failure states of the record file (cannot open, already exists, write fails mid-run) specified, with what happens to the next send? [Coverage, Spec §FR-010, Edge Cases]
- [ ] CHK014 Are overflow, negative counts and an unknown price covered with a defined result rather than 0? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is the rollover between keys covered in the per-key comparison, including an unresolved request on the second key? [Coverage, Spec §US3]
- [ ] CHK016 Is a mock provider's record defined so it can never count as a real model's spend? [Coverage, Spec §Edge Cases]

## Non-Functional, Privacy and Safety

- [ ] CHK017 Is the list of what a record must never contain (prompt, answer, key, credential, e-mail, path) explicit? [Security, Spec §FR-011]
- [ ] CHK018 Is it stated that writing records never sends, retries, resends or switches a provider or key, and that reservation before send is unchanged? [Safety, Spec §FR-012]
- [ ] CHK019 Is the old route (no record option given) defined as unchanged behaviour, with the existing ledger formats untouched? [Compatibility, Spec §FR-013]
- [ ] CHK020 Is the place of the record file bounded (inside the run's folder, never in a repository)? [Privacy, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK021 Does each of the eight ledger acceptance items map to a story, a requirement and a planted failure that the spec names? [Traceability, Spec §Traceability, §SC-002]
- [ ] CHK022 Is the operator-run part (paid runs, comparison with the provider's usage page) separated from the agent-doable part, with no live call planned? [Scope, Spec §Who does what]
- [ ] CHK023 Is any change in existing booking behaviour caused by the shared charge rule stated, with its direction (stricter, never looser)? [Dependency, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
