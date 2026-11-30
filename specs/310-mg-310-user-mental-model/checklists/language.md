# Language Requirements Quality Checklist: MG-310

**Purpose**: Unit tests for the MG-310 requirements (glossary, labels, workflows)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all 17 required terms enumerated, including the four save-state labels? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is a mapping from every renamed current label to its Studio 2.0 label required? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the six sample workflows required to cover offline work, recovery and per-role provider use, not only the happy path? [Coverage, Spec §US2]
- [x] CHK004 - Is a relationship description required that connects every term? [Completeness, Spec §US3]
- [x] CHK005 - Are terms for locks and uncertain task outcomes either defined or explicitly deferred to MG-313? [Gap, Spec §FR-001]

## Requirement Clarity

- [x] CHK006 - Is "plain language" made measurable (word limit, no avoided words in definitions)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "label context" defined precisely enough to decide every line of a document? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the distinction between candidate, proposal and alternative stated without overlap? [Clarity, Spec §US3]
- [x] CHK009 - Is the distinction between version, revision and branch stated without overlap? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK010 - Do the save-state labels match the global header states defined in MG-309? [Consistency, Spec §FR-002]
- [x] CHK011 - Are draft and accepted defined consistently with the autonomous-mode rule that drafts never change the accepted song without promotion? [Consistency, Spec §FR-007]
- [x] CHK012 - Is "role" consistent with the 20 existing role profiles and not presented as an independent person or chat? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK013 - Are SC-001..SC-004 objectively checkable by the checker and self-test? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Cases

- [x] CHK014 - Is the treatment of quoted current labels and research quotations defined so they are not false failures? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are plural and verb forms of avoided words handled by explicit listing rather than stemming? [Clarity, Spec §Clarifications]

## Non-Functional, Privacy, Evidence

- [x] CHK016 - Does the provider definition state that a provider receives data only after consent and that local endpoints may still forward data? [Gap, Spec §FR-001]
- [x] CHK017 - Does the spec state that the workflows are a consistency test and not evidence of user comprehension? [Assumption, Spec §Assumptions]
- [x] CHK018 - Is each term decision traceable to a verified source or Round 3 decision? [Traceability, Spec §FR-008]

## Notes

- Gaps resolved in the spec: FR-009 (lock and uncertain defined as supporting terms; uncertain detailed in MG-313) and FR-010 (provider definition includes consent and local-forwarding caveat).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; doc artefacts cross-checked against their checker output (0 defects) and the source code they reference.
