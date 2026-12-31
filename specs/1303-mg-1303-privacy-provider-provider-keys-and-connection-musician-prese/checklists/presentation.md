# Presentation Requirements Checklist: MG-1303

**Purpose**: Requirements-quality review of connect presentation, error remedies and the setup summary
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Key versus connection problems

- [ ] CHK001 Is every connect result kind assigned to exactly one problem class? [Completeness, Spec §FR-001, Contract table]
- [ ] CHK002 Are "no models" and "no access" both named as key problems? [Clarity, Spec §FR-001, §US1]
- [ ] CHK003 Is "no connection-failed announcement" stated as "no failure passed to the connection status"? [Measurability, Spec §FR-002]
- [ ] CHK004 Is the connection-problem path required to behave as today? [Consistency, Spec §FR-003, §US1-3]
- [ ] CHK005 Is the cancelled case defined (nothing announced)? [Edge Case, Spec §FR-003]

## Remedies

- [ ] CHK006 Are the billing and overload remedies stated with their content (where to act, no resend)? [Clarity, Spec §US2-1, §US2-2, §FR-005]
- [ ] CHK007 Is it required that every failure kind has a non-empty remedy? [Coverage, Spec §FR-004, §SC-002]
- [ ] CHK008 Is the set of failures that get the billing remedy defined (402 and billing errors, not key-ring cap stops)? [Clarity, Spec §Clarifications]
- [ ] CHK009 Are key, prompt and response texts excluded from notices? [Completeness, Spec §FR-005]

## Setup summary

- [ ] CHK010 Is "target workspace" defined, with the chosen reading of "connection" noted? [Ambiguity, Spec §Input, §Clarifications]
- [ ] CHK011 Are the summary items listed (folder, program, version, exact arguments with placeholders)? [Completeness, Spec §FR-006, §Key Entities]
- [ ] CHK012 Is a stale confirmation defined and its refusal code given? [Edge Case, Spec §FR-007, §US3-3]
- [ ] CHK013 Is the program-not-found case addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is it stated that the summary never includes prompt, key, e-mail or variable values? [Completeness, Spec §Edge Cases]

## Old route and scope

- [ ] CHK015 Is a route already on in stored settings defined to stay on, and is turning off free of the summary? [Coverage, Spec §FR-008]
- [ ] CHK016 Is it stated that nothing in this feature sends a request or starts the program? [Completeness, Spec §FR-009]
- [ ] CHK017 Are the dialog, notice widget and summary panel marked as GUI splits? [Scope, Spec §Assumptions, Plan §Splits]

## Test coverage

- [ ] CHK018 Does each acceptance item have one named test and a failure plant? [Traceability, Spec §Traceability]
- [ ] CHK019 Are the success criteria countable (announcements, remedy gaps, refused attempts)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK020 Are mock and fake inputs required so no provider or program is reached in tests? [Coverage, Spec §Edge Cases]

Open again since 2026-12-31: the spec changed after these boxes were judged.
