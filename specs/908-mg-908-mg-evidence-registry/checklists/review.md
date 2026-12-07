# Requirements Review Checklist: mg_evidence registry, selfcheck, transcript verify (MG-908)

**Purpose**: Unit tests for the requirements of MG-908 (completeness, consistency between FR and Clarifications/plan, testability, equality with the Python oracle, no network, secret handling, condition 9, evidence logs named)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Are all six commands named with every argument the contract uses? [Completeness, Spec §FR-001..FR-007, contracts/evidence-registry.md]
- [x] CHK002 - Are the eight selfcheck checks named with the phase each belongs to? [Completeness, Spec §Input, FR-005]
- [x] CHK003 - Are the Python functions each command reproduces named (oracle defined)? [Completeness, Spec §Input, FR-001..FR-007]
- [x] CHK004 - Are the result schemas required as files? [Completeness, Spec §FR-013]
- [x] CHK005 - Are the planted registry edits and transcript tamper cases enumerated? [Completeness, Spec §US1.5, US3.2]

## Requirement Clarity

- [x] CHK006 - Is "the same result" defined as byte equality of canonical JSON (and status/detail for selfcheck)? [Clarity, Spec §US1-US3, FR-005]
- [x] CHK007 - Is the secret-like rule defined by its patterns and its scope (every word, before dispatch)? [Clarity, Spec §US3.3, FR-008, Clarifications]
- [x] CHK008 - Is the observer and its failure behaviour defined (observer error fails the check)? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK009 - Is the op verify result shape defined for each outcome? [Clarity, Spec §Clarifications, FR-007]

## Requirement Consistency

- [x] CHK010 - Does FR-012 agree with Clarification 5 on planted `--bin-root` use? [Consistency, Spec §FR-012]
- [x] CHK011 - Do the exit codes in the contract match FR-001..FR-005 and the edge cases? [Consistency]
- [x] CHK012 - Does the plan's observer difference appear in the spec's Assumptions? [Consistency, Spec §Assumptions, plan.md Complexity]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion countable (100% cases, 8 defects, at least 14 tamper cases, 3 of 3 tests)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK014 - Are Given/When/Then scenarios given for each story? [Coverage, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are unreadable and malformed registries, missing entry texts, missing source_commit and missing run folders covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are an unavailable observer and a non-JSON transcript line covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the secret refusal for help and unknown commands covered? [Edge Case, Spec §Edge Cases]

## Non-Functional: offline, privacy, determinism

- [x] CHK018 - Is it required that mg_evidence links no network library (observer started as a program)? [Security, Spec §FR-006]
- [x] CHK019 - Is it required that a refused secret is never echoed or recorded (position only)? [Privacy, Spec §FR-008, SC-004]
- [x] CHK020 - Are repeat identity and relative paths required? [Determinism, Spec §FR-009]
- [x] CHK021 - Are inputs limited to dev, synthetic, planted and recorded dev sessions, with holdout, backup and sealed briefs excluded? [Security, Spec §FR-012]

## Dependencies, Assumptions, Evidence

- [x] CHK022 - Is condition 9 required with the real fixture sources and the key list named? [Traceability, Spec §FR-010, research.md D5]
- [x] CHK023 - Are the predecessor (MG-906) and the removal of the oracle in R named? [Dependency, Spec §Input]
- [x] CHK024 - Are the evidence logs named (CTest names, pass lines, rows O1/O4/O6)? [Traceability, Spec §FR-011]
