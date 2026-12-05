# Build Requirements Quality Checklist: Located voice-leading checkers

**Purpose**: Unit tests for the requirements of MG-742 (domain set: build), reviewed before `/speckit-tasks`
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate. Scope: this feature (P2 out-of-scope items excluded).

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Does every behaviour (located findings, metric consistency, oracle agreement, refusal, not-applicable) have Given/When/Then scenarios? [Completeness, Spec §User Stories 1-3]
- [ ] CHK002 Are negative cases specified for each rule family (hard negatives, perturbations, oracle failure, non-monophonic refusal)? [Completeness, Spec §US1-3]
- [ ] CHK003 Are all eight rule ids named, with their severity and evidence fields sourced to a single document? [Completeness, Spec §FR-001, FR-002]
- [ ] CHK004 Are all not-applicable reasons for the `vl.*` rules listed, including `no_upper_pair`? [Completeness, Spec §FR-004]
- [ ] CHK005 Are the four rate metrics and the two non-rate voice.* metrics each assigned an explicit treatment? [Completeness, Spec §Clarifications Q4, US2]
- [ ] CHK006 Is the input validation list for plain note lists specified, with the refusal code? [Completeness, Spec §FR-010]
- [ ] CHK007 Is the handling of a label that contradicts the definitions specified? [Completeness, Spec §FR-004a]

## Requirement Clarity

- [ ] CHK008 Are success criteria measurable as counts or exact equalities (100%, 96 of 96, 2 tests, 0 changed values)? [Clarity, Spec §SC-001..SC-006]
- [ ] CHK009 Is "equals" for metric versus derived rate defined (exact, unknown iff zero observations)? [Clarity, Spec §US2 scenario 1, FR-006]
- [ ] CHK010 Are "metric reading" and "definitions reading" defined and kept apart in every finding? [Clarity, Spec §FR-007, Plan §Summary]
- [ ] CHK011 Are "R6-004 songs" and "development split" defined by location? [Clarity, Spec §Assumptions]
- [ ] CHK012 Is the matching key for comparing findings defined (rule id, subtype, voices, tick) and the scoring reading stated? [Clarity, Spec §US1 scenario 1, US3 scenario 1]

## Requirement Consistency

- [ ] CHK013 Do the requirements agree with the Clarifications (metrics unchanged, reference black box only, offline, four rate metrics, no preprocessing)? [Consistency, Spec §Clarifications, FR-006, FR-008, FR-011, FR-012]
- [ ] CHK014 Do plan Assumptions and Known issues agree with the spec (oracle scope = development split, polyphonic tracks refused, preprocessing deferred)? [Consistency, Plan §Assumptions, §Known issues]
- [ ] CHK015 Is the divergence note consistent across spec and plan (MG-728 at `695fa545`, implement waits for MG-728 done)? [Consistency, Spec §Predecessor status, Plan §Predecessor]
- [ ] CHK016 Are the not-applicable reasons and evidence fields consistent with the MG-728 contract at `695fa545`? [Consistency, Plan §Design, contracts/voice-checker-api.md]

## Error and exit-code semantics

- [ ] CHK017 Does the feature avoid new exit codes, using named diagnostics for refusals and leaving exit mapping (R6-061 table) to a later CLI? [Error semantics, contracts/voice-checker-api.md §Refusals]
- [ ] CHK018 Are reference exit codes (1, 2, 3, 5) given a defined meaning in the oracle step, never a verdict? [Error semantics, Spec §US3 scenario 4]

## Traceability

- [ ] CHK019 Does every acceptance item map to one of the two named tests? [Traceability, Spec §SC-006, Plan §Test approach]
- [ ] CHK020 Is the evidence location and content named (command, exit code, log sha256, revision under `.autonomy/evidence/MG-742/`)? [Traceability, Spec §SC-006, Plan §Evidence]
- [ ] CHK021 Are the plan-entry acceptance items (rates equal on R6-004 songs, planted locations found, no metric or golden change, ctest regex) all reflected in success criteria? [Traceability, Spec §SC-001..SC-006]

## Constraints

- [ ] CHK022 Is the Qt-free, I/O-free core placement stated for the checker? [Constraint, Spec §FR-001, Plan §Technical Context]
- [ ] CHK023 Are offline, zero-connection and 0 USD stated? [Constraint, Spec §FR-012]
- [ ] CHK024 Is the independence rule (B5) stated as a requirement and in the test approach, including what must never be opened? [Constraint, Spec §FR-011, Plan §Predecessor and independence]
- [ ] CHK025 Is it stated that no credentials or personal data appear in evidence or outputs (only note data and hashes)? [Constraint, Privacy, Gap]

## Edge Cases

- [ ] CHK026 Are boundary cases specified (exact octave spacing, pitch on a range bound, one-onset crossing, octave shift, crossed pair, rest within the window, one-voice passage, empty passage, other meters)? [Edge Case, Spec §Edge Cases]
- [ ] CHK027 Is the case "no Python interpreter" specified without a silent skip? [Edge Case, Spec §US3 scenario 3]
