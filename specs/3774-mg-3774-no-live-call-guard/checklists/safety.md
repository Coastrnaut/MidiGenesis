# Safety Requirements Quality Checklist: No live model call outside a consented run

**Purpose**: Unit tests for the requirements of MG-3774 (guard coverage, stand-ins, logging, CTest mechanism, usage argument rule)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all four live routes (Claude Code program, Claude API, compatible HTTPS, local LM Studio) named as covered? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Are the usage reader, the version probe and the tool-bridge client's own start included in the program route? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK003 - Is the point "before any process launch or connection" defined for both choke points (including name lookups)? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the requirements for logging a refusal (stream, fields, what is never included) specified? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the governance check's failure output (naming the test) and its self-proof on a planted listing required? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 - Is the switch value that turns the guard on stated exactly (only `1`)? [Clarity, Spec §Edge Cases, Clarifications]
- [x] CHK007 - Is "planted stand-in" defined precisely for both programs and HTTP targets, including which hosts count as loopback? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the usage-argument rule stated as an exact match (item after `-p` is `/usage`, `-p` once) with its failure code? [Clarity, Spec §FR-009]
- [x] CHK009 - Is the refusal failure code named identically everywhere (`provider.live_refused`)? [Clarity, Spec §FR-001..FR-002, Contract]

## Requirement Consistency

- [x] CHK010 - Do the refusal ordering rules keep existing policy refusal codes, consistent with the "unchanged otherwise" requirement? [Consistency, Spec §FR-002, §FR-010]
- [x] CHK011 - Is the governance check's "no exceptions" rule consistent with the planted-stand-in allowance (stand-ins are handled by the guard, not by exempting tests)? [Consistency, Spec §FR-003, §FR-008]
- [x] CHK012 - Is the AC-4 test of the off setting consistent with every test carrying the switch (the test turns it off in-process)? [Consistency, Spec §US4, Research R7]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are requirements defined for a registered loopback port with nothing listening? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the behaviour for an unreadable program file specified? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is a renamed or copied fake program addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is a refusal inside a factory batch addressed (stop, no retry, no provider switch)? [Exception Flow, Spec §Edge Cases, §FR-005]
- [x] CHK017 - Are tests that depend on an unplanted dead loopback port addressed? [Coverage, Clarifications]

## Non-Functional (Security, Privacy)

- [x] CHK018 - Does the spec forbid prompt text, keys and environment values in the refusal line? [Privacy, Spec §FR-004]
- [x] CHK019 - Is "no silent fallback" stated for refusals (no switch to another provider or to offline)? [Security, Spec §FR-005]
- [x] CHK020 - Is it stated that the self-declared fake flag alone does not make a program a stand-in? [Security, Research R3]
- [x] CHK021 - Is "never through a shell" defined so it can be judged (argument list start, no shell command line built)? [Clarity, Spec §FR-009, Research R6]

## Acceptance Criteria Quality

- [x] CHK022 - Are the success criteria countable (routes refused, processes and connections started, share of tests carrying the switch)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK023 - Is "unchanged" for consented runs measurable (send count and records)? [Measurability, Spec §FR-010, §SC-004]

## Dependencies and Assumptions

- [x] CHK024 - Is the assumption that Claude Code never carries the marker recorded? [Assumption, Spec §Assumptions]
- [x] CHK025 - Is the CMake version needed by the central mechanism stated? [Dependency, Plan §Technical Context]
- [x] CHK026 - Are the out-of-scope areas (consent, credentials, CHART, composer session) listed? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
