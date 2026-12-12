# Audit and Privacy Requirements Checklist: Persist resolved sampler values and runtime identity per provider call

**Purpose**: Unit tests for the requirements of MG-1228 (audit completeness, privacy, failure handling)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (the feature agent, per CLAUDE.md) judged the requirement-quality item met.

## Requirement Completeness

- [x] CHK001 - Are all recorded sampler fields named, with the allowed states for each? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all recorded runtime fields named, with the allowed states and the weights-hash source? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the moment of writing (before the send) stated as a requirement? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the behaviour when the record cannot be written specified, with a failure code? [Exception Flow, Spec §FR-006]
- [x] CHK005 - Is the storage form and its append-only rule specified? [Completeness, Spec §FR-007, §Clarifications]

## Requirement Clarity

- [x] CHK006 - Is "actually sent" defined per route (which fields each route sends)? [Clarity, Spec §Assumptions]
- [x] CHK007 - Is "unavailable" defined with a mandatory non-empty reason? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the accepted format of a server-reported hash defined? [Clarity, Spec §FR-003]
- [x] CHK009 - Is number precision of stored values defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Do the edge cases agree with FR-001 about calls refused after the record is written? [Consistency, Spec §Edge Cases]
- [x] CHK011 - Do the record fields in Key Entities match FR-002, FR-003 and FR-005? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Does each ledger AC map to a measurable SC (AC-1..AC-4 -> SC-001..SC-004)? [Measurability]
- [x] CHK013 - Is the substitute for the missing AM-1155-DISPATCH fixture stated explicitly? [Traceability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are multi-call loops covered (one record per call, ordered)? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Is an unreadable weights file addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is a torn log line addressed on read? [Recovery, Spec §FR-007]

## Privacy and Non-Functional

- [x] CHK017 - Are prompt text, credentials and file paths excluded from records? [Privacy, Spec §FR-005, §FR-010]
- [x] CHK018 - Is it stated that nothing is downloaded or probed to find runtime identity? [Privacy, Spec §Assumptions]
- [x] CHK019 - Are mock-only tests and the Qt-free core stated? [Constraint, Spec §FR-009]
- [x] CHK020 - Is the out-of-scope wiring into every live route stated? [Scope, Spec §Assumptions]

## Notes

- Evaluated 2026-12-12: 20/20 met after fixing the refused-call edge case (it contradicted FR-001) and defining the
  server hash format.
