# Consent Requirements Checklist: MG-566 Provider consent and privacy race

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (withdrawal, retention, minimization)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Are all three request states at withdrawal (completed, running, queued) given explicit outcomes? [Completeness, Spec §FR-002..FR-004]
- [ ] CHK002 - Are branch switch and restart both required to send nothing? [Completeness, Spec §FR-005]
- [ ] CHK003 - Is the behaviour after a new grant (only a new provider instance may send) specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "no new unauthorized requests" defined by countable transmissions (endpoint requests and transport attempts)? [Clarity, Spec §FR-001]
- [ ] CHK005 - Are the redacted categories (key-like secrets, paths, e-mail addresses) enumerated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK006 - Is retention of completed results consistent with withdrawal (no deletion of the person's music)? [Consistency, research R1]
- [ ] CHK007 - Are session and persistent grants treated consistently after restart? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 countable from the test's checkpoints? [Measurability, contracts/consent-race-oracle.md]

## Scenario Coverage

- [ ] CHK009 - Is withdrawal between two queued requests covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the limitation to single-thread deterministic interleavings stated? [Assumption, Spec §Assumptions]

## Non-Functional Requirements

- [ ] CHK011 - Is it explicit that no real provider is contacted and the endpoint is labelled scripted? [Clarity, Spec §FR-007]
- [ ] CHK012 - Is keyboard/accessibility impact stated (no new UI)? [Coverage, Spec §Non-goals]

## Dependencies and Assumptions

- [ ] CHK013 - Are MG-171, MG-179, MG-482, MG-486, MG-487, MG-339/341, MG-346, MG-382 referenced? [Traceability, Spec header]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
