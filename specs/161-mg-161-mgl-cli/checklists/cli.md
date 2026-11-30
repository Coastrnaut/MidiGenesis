# CLI Requirements Quality Checklist: MG-161 MGL CLI

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are arguments, options and outputs specified for every subcommand? [Completeness, Spec §Clarifications]
- [x] CHK002 - Is every exit code mapped to concrete failure classes, including how diagnostics are classified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the stdout/stderr split and diagnostic line format specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "usage error" defined precisely (bad seed, missing options, conflicting options)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the output format choice (text vs JSON) for written plans unambiguous? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 - Are exit codes consistent with the existing CLI convention (MG-121)? [Consistency, Spec §FR-002]
- [x] CHK007 - Are patch semantics consistent with MG-159 (revision, locks, no partial writes)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK008 - Can "every exit code produced by at least one test" be verified from the test list? [Measurability, Spec §SC-001]
- [x] CHK009 - Is determinism measured by byte comparison of output files? [Measurability, Spec §SC-002]

## Scenario & Edge Case Coverage

- [x] CHK010 - Are missing, unreadable, oversized and unwritable files addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Are mismatched plan/project pairs addressed for patch and revision? [Edge Case, Spec §Edge Cases]

## Non-Functional, Security & Dependencies

- [x] CHK012 - Is the core-only link requirement (no Qt, no network) stated and tied to the architecture rules? [Security, Spec §FR-001]
- [x] CHK013 - Are input size limits stated? [Security, Spec §Clarifications]
- [x] CHK014 - Is the "inputs never modified unless named as outputs" rule stated? [Safety, Spec §FR-006]

## Evidence & Regression

- [x] CHK015 - Is preservation of existing CLI commands and their tests required? [Regression, Spec §FR-008]
- [x] CHK016 - Is the evidence to store per build configuration specified? [Traceability, Spec §SC-004]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
