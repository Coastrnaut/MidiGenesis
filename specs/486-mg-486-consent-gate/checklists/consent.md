# Consent Gate Requirements Checklist: MG-486

**Purpose**: Unit tests for the requirements of the consent gate and the loopback consent policy (reviewer gate)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the lead judged the requirement-quality criterion satisfied. Defaults (no interactive answers): standard depth, PR reviewer, with the focus on zero unauthorized requests and on resume/revocation semantics.

## Requirement Completeness

- [ ] CHK001 Are all outbound paths enumerated (compose, composer session, studio check, connection test, model list, owner tools)? [Completeness, Spec §FR-002, §FR-005]
- [ ] CHK002 Is the failure outcome (kind and code) specified for every refused path? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK003 Are the persisted key, its two values and its default documented? [Completeness, Spec §FR-008, data-model]
- [ ] CHK004 Is the set of code locations allowed to write grants defined? [Completeness, Spec §FR-007, contract]

## Requirement Clarity

- [ ] CHK005 Is "zero requests" defined as zero connections reaching the destination (not just zero completed responses)? [Clarity, Spec §SC-001]
- [ ] CHK006 Is "no automatic re-authorization" distinguished from honouring a persistent grant? [Clarity, Clarifications Q1]
- [ ] CHK007 Is "local actions as configured" defined unambiguously? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 Do the capability flags, the factory rule, the adapters and model listing all follow the same single rule? [Consistency, Spec §FR-002]
- [ ] CHK009 Is the default policy consistent with MG-171's loopback decision (no behaviour change)? [Consistency, Spec §NFR-002, US3]
- [ ] CHK010 Is the prompt/no-prompt split between compose paths and status checks consistent with the human-control rules? [Consistency, Clarifications Q4, Spec §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are revocation during an in-flight request and revocation with queued requests both covered? [Coverage, Spec §FR-006]
- [ ] CHK012 Is the restart scenario covered for session grants, persistent grants and revoked grants? [Coverage, Spec §US2]
- [ ] CHK013 Is the behaviour for an unknown or damaged stored policy value specified as fail-closed? [Edge Case, Spec §FR-008]
- [ ] CHK014 Is a substituted (mock) adapter prevented from weakening the policy? [Edge Case, Gap]
- [ ] CHK015 Is the effect of revoking one destination on other destinations specified? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, accessibility, evidence)

- [ ] CHK016 Is it stated that the policy and grants contain no secrets or prompt text? [Privacy, Spec §NFR-003]
- [ ] CHK017 Is the new setting required to be keyboard accessible and to carry an accessible name? [Accessibility, Gap]
- [ ] CHK018 Is the core part required to stay Qt-free and network-free? [Architecture, Spec §NFR-001]
- [ ] CHK019 Is the evidence required to use loopback fakes only, with no real provider calls? [Evidence, Spec §Input]

## Dependencies and Assumptions

- [ ] CHK020 Is the divergence from the nominal predecessor MG-485 recorded with its reason? [Dependency, Spec header]
- [ ] CHK021 Is the deferral of durable per-workspace consent records to MG-317+ recorded? [Assumption, Spec §Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
