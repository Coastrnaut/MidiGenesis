# Privacy and Contract Requirements Checklist: Statistics-only content scope for remote role tools

**Purpose**: Unit tests for the requirements of MG-1227 (privacy guarantee, CLI and API contract)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (the feature agent, per CLAUDE.md "review checklists before implement") judged the
requirement-quality item met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the set of tools withheld under statistics only named exactly? [Completeness, Spec §Clarifications, §FR-002]
- [x] CHK002 - Are both bindings (session and workspace) covered by the withholding requirement? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the behaviour for a model call to a withheld tool specified (refusal, no handler, no resend)? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the privacy summary statement specified with its id and the condition for its presence? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the CLI option specified with its values, default, error code and exit code? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "statistics only" defined by what is and is not offered rather than by an adjective? [Clarity, Spec §Context, §FR-002]
- [x] CHK007 - Is it clear whether the scope also changes the musical summary sent with every request? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is it clear which provider kinds the scope applies to (not only remote ones)? [Clarity, Spec §FR-010]

## Requirement Consistency

- [x] CHK009 - Do the default-behaviour requirements (FR-005, US3, SC-004) agree that the default output is byte-identical? [Consistency]
- [x] CHK010 - Are the scope value names consistent between the spec, the CLI spelling and the result field? [Consistency, Spec §FR-001, §FR-006, contracts/content-scope.md]

## Acceptance Criteria Quality

- [x] CHK011 - Does each ledger acceptance criterion AC-1..AC-4 map to a measurable success criterion? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 - Is the evidence for AC-1 a recording of the requests actually sent (not a UI state)? [Measurability, Spec §US1 Independent Test]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are roles without `song.notes` in their set addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is an unknown scope value addressed before anything is sent? [Exception Flow, Spec §Edge Cases, §FR-006]
- [x] CHK015 - Is the dry-run case addressed? [Coverage, Spec §Edge Cases]

## Non-Functional and Privacy

- [x] CHK016 - Are no-real-send and mock-only test requirements stated? [Privacy, Spec §FR-008]
- [x] CHK017 - Is it stated where the mode is stored (provider settings, resume record) and that songs do not hold it? [Privacy, Spec §Assumptions]
- [x] CHK018 - Is the enforcement point required to be below the user interface (no UI-only hide)? [Security, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK019 - Is it defined which tools are allowed, and what happens to a tool that nobody has checked? [Assumption, Spec §FR-021, §Assumptions]
- [x] CHK020 - Are the studio controls, and the routes without the mode, stated explicitly? [Scope, Spec §FR-015..FR-020, §Assumptions]

## Notes

- Evaluated 2026-12-12 against spec.md, plan.md and contracts/content-scope.md: 20/20 met after adding FR-010 and
  moving FR-009 into order.
- Evaluated again 2026-12-12 after the connect work and the third review (CHK017, CHK019 and CHK020 reworded): 20/20 met.
