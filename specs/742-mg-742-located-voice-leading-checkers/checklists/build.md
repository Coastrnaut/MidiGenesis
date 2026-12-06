# Build Requirements Quality Checklist: Located voice-leading checkers

**Purpose**: Unit tests for the requirements of MG-742 (domain set: build), reviewed before `/speckit-tasks`
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate. Scope: this feature (P2 out-of-scope items excluded).

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Does every behaviour (located findings, metric consistency, oracle agreement, refusal, not-applicable) have Given/When/Then scenarios? [Completeness, Spec §User Stories 1-3]
- [x] CHK002 Are negative cases specified for each rule family (hard negatives, perturbations, oracle failure, non-monophonic refusal)? [Completeness, Spec §US1-3]
- [x] CHK003 Are all eight rule ids named, with their severity and evidence fields sourced to a single document? [Completeness, Spec §FR-001, FR-002]
- [x] CHK004 Are all not-applicable reasons for the `vl.*` rules listed, including `no_upper_pair`? [Completeness, Spec §FR-004]
- [x] CHK005 Are the four rate metrics and the two non-rate voice.* metrics each assigned an explicit treatment? [Completeness, Spec §Clarifications Q4, US2]
- [x] CHK006 Is the input validation list for plain note lists specified, with the refusal code? [Completeness, Spec §FR-010]
- [x] CHK007 Is the handling of a label that contradicts the definitions specified? [Completeness, Spec §FR-004a]

## Requirement Clarity

- [x] CHK008 Are success criteria measurable as counts or exact equalities (100%, 96 of 96, 2 tests, 0 changed values)? [Clarity, Spec §SC-001..SC-006]
- [x] CHK009 Is "equals" for metric versus derived rate defined (exact, unknown iff zero observations)? [Clarity, Spec §US2 scenario 1, FR-006]
- [x] CHK010 Are "metric reading" and "definitions reading" defined and kept apart in every finding? [Clarity, Spec §FR-007, Plan §Summary]
- [x] CHK011 Are "R6-004 songs" and "development split" defined by location? [Clarity, Spec §Assumptions]
- [x] CHK012 Is the matching key for comparing findings defined (rule id, subtype, voices, tick) and the scoring reading stated? [Clarity, Spec §US1 scenario 1, US3 scenario 1]

## Requirement Consistency

- [x] CHK013 Do the requirements agree with the Clarifications (metrics unchanged, reference black box only, offline, four rate metrics, no preprocessing)? [Consistency, Spec §Clarifications, FR-006, FR-008, FR-011, FR-012]
- [x] CHK014 Do plan Assumptions and Known issues agree with the spec (oracle scope = development split, polyphonic tracks refused, preprocessing deferred)? [Consistency, Plan §Assumptions, §Known issues]
- [x] CHK015 Is the divergence note consistent across spec and plan (MG-728 at `695fa545`, implement waits for MG-728 done)? [Consistency, Spec §Predecessor status, Plan §Predecessor]
- [x] CHK016 Are the not-applicable reasons and evidence fields consistent with the MG-728 contract at `695fa545`? [Consistency, Plan §Design, contracts/voice-checker-api.md]

## Error and exit-code semantics

- [x] CHK017 Does the feature avoid new exit codes, using named diagnostics for refusals and leaving exit mapping (R6-061 table) to a later CLI? [Error semantics, contracts/voice-checker-api.md §Refusals]
- [x] CHK018 Are reference exit codes (1, 2, 3, 5) given a defined meaning in the oracle step, never a verdict? [Error semantics, Spec §US3 scenario 4]

## Traceability

- [x] CHK019 Does every acceptance item map to one of the two named tests? [Traceability, Spec §SC-006, Plan §Test approach]
- [x] CHK020 Is the evidence location and content named (command, exit code, log sha256, revision under `.autonomy/evidence/MG-742/`)? [Traceability, Spec §SC-006, Plan §Evidence]
- [x] CHK021 Are the plan-entry acceptance items (rates equal on R6-004 songs, planted locations found, no metric or golden change, ctest regex) all reflected in success criteria? [Traceability, Spec §SC-001..SC-006]

## Constraints

- [x] CHK022 Is the Qt-free, I/O-free core placement stated for the checker? [Constraint, Spec §FR-001, Plan §Technical Context]
- [x] CHK023 Are offline, zero-connection and 0 USD stated? [Constraint, Spec §FR-012]
- [x] CHK024 Is the independence rule (B5) stated as a requirement and in the test approach, including what must never be opened? [Constraint, Spec §FR-011, Plan §Predecessor and independence]
- [x] CHK025 Is it stated that no credentials or personal data appear in evidence or outputs (only note data and hashes)? [Constraint, Privacy, Gap]

## Edge Cases

- [x] CHK026 Are boundary cases specified (exact octave spacing, pitch on a range bound, one-onset crossing, octave shift, crossed pair, rest within the window, one-voice passage, empty passage, other meters)? [Edge Case, Spec §Edge Cases]
- [x] CHK027 Is the case "no Python interpreter" specified without a silent skip? [Edge Case, Spec §US3 scenario 3]
- [x] CHK028 Does the spec decide each performed-MIDI and pop-texture point (quantisation, overlaps, voice separation, pop scope, version per finding), specifying it or scoping it out with a reason? [Coverage, Spec §Performed MIDI and pop texture, FR-014]
- [x] CHK029 Are the research-ruling constraints stated as requirements with their limits named (C1 appoggiatura false-positive class until MG-874, C2 no pad-track verdicts and a separate pop class, C3 D1 onset-count reading named for crossing)? [Constraint, Spec §Constraints and limitations, Plan §Known issues K8]
- [x] CHK030 Do the Clarification answer Q5, the performed-MIDI table and plan K2 agree on where the scoped-out preprocessing goes (MG-874)? [Consistency, Spec §Clarifications, §Performed MIDI and pop texture, Plan K2]
- [x] CHK031 Is the scoring rule for worked examples and rule passages stated as an exact multiset with its source cited (MG-728 contract section and commit)? [Clarity, Spec §FR-015, US1 scenarios 1 and 3]
- [x] CHK032 Are the metric reading's rule ids, schema and scope distinct from the definitions reading, and is the rate worded as descriptive, not construct validity? [Consistency, Spec §FR-006, FR-007, US2]
- [x] CHK033 Is every finding class (sourced verdict, pop convention observation, metric observation) defined with the consumer rule? [Completeness, Spec §FR-014, C2, contracts/voice-checker-api.md]
- [x] CHK034 Are the song adapter's role order, chord derivation and key handling specified with their failure signals (`key_change`, `no_key`, `theory.notes_invalid`)? [Completeness, Spec §FR-017, Plan §API]
- [x] CHK035 Is the out-of-scope signal for humanised timing, meter and PPQ defined with measurable thresholds (40-tick grid, 120-tick gap)? [Clarity, Spec §FR-016, US1 scenario 7]
- [x] CHK036 Are ambiguous definition clauses resolved by recorded product readings with deciding sentences, and is oracle triage decided in advance? [Consistency, Plan §Product reading decisions, Spec §US3 scenario 2]
- [x] CHK037 Is it specified that a skipped oracle fails, and that development-split agreement is never an E51 result? [Error semantics, Spec §US3 scenario 3, SC-005]
- [x] CHK038 Does every red-team finding have a written disposition, with deferred parts naming a real MG id and a spec line? [Traceability, redteam-dispositions.md, Spec §Assumptions]
