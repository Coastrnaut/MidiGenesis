# Paid-route Safety Requirements Checklist: Authorization record and real dry-run

**Purpose**: Unit tests for the requirements of MG-1078 (no-send, authorization, consent, privacy, refusal codes, test evidence)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is every command that can send to a provider named in the authorization requirement, including the retry path of `resolve`? [Completeness, Spec §FR-005]
- [ ] CHK002 - Are the artefacts a dry run must not create (spend file, key-ring ledger, checkpoint, wire log, lock) listed exhaustively? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is every field of `mg.auth/1` defined with type, range and form? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the spy's counted quantities enumerated? [Completeness, Spec §FR-002]
- [ ] CHK005 - Is the set of commands with a dry-run option named (and the ones without)? [Completeness, Spec §SC-001]
- [ ] CHK006 - Is the exit-code mapping of every refusal code stated? [Completeness, Spec §FR-005, §FR-009]

## Requirement Clarity

- [ ] CHK007 - Is "before anything else" for option refusal made precise (before share resolution, lock and file writes)? [Clarity, Spec §US3]
- [ ] CHK008 - Is the effective cap rule unambiguous (minimum of record, --cap and share; exact integers)? [Clarity, Spec §FR-007]
- [ ] CHK009 - Is the timestamp form and the clock source defined? [Clarity, Spec §Clarifications, Edge Cases]
- [ ] CHK010 - Is "provider swap" defined for both provider kind and model? [Clarity, Spec §FR-010]
- [ ] CHK011 - Is the planted-send switch's reachability (never from the command line) stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK012 - Does the list of common option names agree between the spec's Clarifications and the CLI contract? [Consistency, Spec §Clarifications, contracts/cli.md]
- [ ] CHK013 - Does the command count in SC-004 match the tool's command list? [Consistency, Spec §SC-004]
- [ ] CHK014 - Do the record's `commands` values (data model) match the commands that require a record? [Consistency, data-model.md, Spec §FR-005]
- [ ] CHK015 - Is the refusal-code order of the contract consistent with the spec's codes? [Consistency, contracts/auth-record.md]

## Acceptance Criteria Quality

- [ ] CHK016 - Is each of R8F39-AC01 and AC04 mapped to a success criterion with a count? [Acceptance Criteria, Spec §SC-001, §SC-005]
- [ ] CHK017 - Is the negative control (planted send) measurable as a pass/fail outcome? [Measurability, Spec §SC-002]
- [ ] CHK018 - Are the named test programs and their evidence logs identified? [Traceability, plan.md Testing, quickstart.md]

## Scenario and Edge Case Coverage

- [ ] CHK019 - Are malformed-record cases (size, UTF-8, duplicate key, integer range) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Is the record + dry-run combination defined? [Coverage, Spec §Edge Cases]
- [ ] CHK021 - Is the mock-run behaviour with and without a record defined? [Coverage, Spec §FR-006, §US2-7]
- [ ] CHK022 - Is the offline variant's dry run defined? [Coverage, Spec §Clarifications]
- [ ] CHK023 - Is the behaviour when the clock cannot be read defined? [Exception Flow, Spec §Edge Cases]

## Non-Functional (Security and Privacy)

- [ ] CHK024 - Is it stated that the approval quote never enters wire logs or refusal messages? [Privacy, Spec §FR-008, contracts/auth-record.md]
- [ ] CHK025 - Is it stated that no test reads keys, credentials or key environment variables and none opens a network connection? [Security, Spec §FR-013, §SC-006]
- [ ] CHK026 - Is the "no silent fallback / no silent switch" rule stated for local-to-cloud and remote-to-remote? [Security, Spec §FR-010, §US4]
- [ ] CHK027 - Is the fail-closed rule for an unknown provider kind stated? [Security, Spec §FR-011]
- [ ] CHK028 - Is it stated that a study or run file cannot raise an owner-only cap? [Security, Spec §FR-007]

## Dependencies and Assumptions

- [ ] CHK029 - Is the relation to MG-1043's kit refusal (not wired here) recorded with its reason? [Dependency, Spec §Assumptions]
- [ ] CHK030 - Is it stated that the frozen binaries and the paid lane are untouched? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
