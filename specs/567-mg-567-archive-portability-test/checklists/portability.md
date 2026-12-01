# Portability Requirements Checklist: MG-567 Archive portability test

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (complete restore, no secret or machine-bound key)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Does the canonical state cover score, history (names, alternatives), sessions, tasks, suggestions and proposals? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all forbidden archive contents enumerated (key text, transcript plaintext and ciphertext, source paths)? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK003 - Is the unchanged source after export required? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "byte-identical canonical state" defined by an exact, deterministic serialization? [Clarity, contracts/portable-import-helper.md]
- [ ] CHK005 - Is the other-machine stand-in described precisely (environment variables, working directory, target path)? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK006 - Is excluding events from the canonical state consistent with the import appending restore events? [Consistency, Spec §Assumptions]
- [ ] CHK007 - Is the default transcript exclusion consistent with MG-355's options? [Consistency, Spec §Non-goals]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 countable from the test output? [Measurability, Spec §SC]

## Scenario Coverage

- [ ] CHK009 - Are path edge cases (spaces, non-ASCII, renamed archive) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the real second machine or account explicitly left to the owner? [Assumption, Clarifications]

## Non-Functional Requirements

- [ ] CHK011 - Is the absence of any cipher or credential code in the importing program required? [Security, Spec §FR-004]
- [ ] CHK012 - Is the no-network property stated? [Gap]

## Dependencies and Assumptions

- [ ] CHK013 - Are MG-353, MG-354, MG-355, MG-356, MG-390, MG-491 referenced? [Traceability, Spec header]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
