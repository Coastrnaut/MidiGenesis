# Build Requirements Quality Checklist: Studio CLI pack reference (MG-754)

**Purpose**: Unit tests for the requirements of the generated studio CLI reference and its checks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 Are the per-command contents of the reference (purpose, side effect, needs, answer fields, exit classes) all named? [Completeness, Spec §FR-002]
- [x] CHK002 Is the single source of the reference (the program's `studio --help --json` table) stated, ruling out hand edits? [Completeness, Spec §FR-001]
- [x] CHK003 Are both sources of used commands (registry studio steps, experiment script calls) named with their locations? [Completeness, Spec §FR-005]
- [x] CHK004 Are the links the reference must carry (guide, command catalog) specified? [Completeness, Spec §FR-002]
- [x] CHK005 Is the output location of the reference fixed to one path, and is docs/lab/paper/ excluded? [Completeness, Spec §FR-001, Edge Cases]

## Requirement Clarity

- [x] CHK006 Is "JSON envelope" defined (the shared envelope once, answer fields per command)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "exit classes" defined as the command table's codes with their keys? [Clarity, Spec §FR-002]
- [x] CHK008 Is "catalog-driven call" defined, and is its treatment (counted, not parsed) stated? [Clarity, Spec §FR-005, Key Entities]
- [x] CHK009 Is "stale" defined as a difference between the committed reference and a fresh generation? [Clarity, Spec §FR-004]
- [x] CHK010 Are the defect kinds the completeness check reports (undocumented, unknown, not in table, plant missed) distinguishable? [Clarity, Spec §FR-006, Contract]

## Requirement Consistency

- [x] CHK011 Do the spec's acceptance scenarios and the contract agree on what each named test checks? [Consistency, Spec §US1-US2, Contract]
- [x] CHK012 Are the exit codes of the pipeline command consistent with the R6-061 classes used by the rest of evidence.py? [Consistency, Contract]
- [x] CHK013 Is the used-command scope consistent with MG-738 (the cookbook is checked there, not collected here)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK014 Are the success criteria countable (percentages, 1 of 1 plant, byte equality)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK015 Is the evidence log named, with what it must contain? [Measurability, Spec §SC-005]
- [x] CHK016 Are the two named tests and their ctest line stated exactly? [Traceability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 Is the behaviour without the studio program (Qt-free core build) specified for both tests? [Coverage, Spec §Edge Cases, Clarifications]
- [x] CHK018 Are help-only calls and entries without studio steps addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is the line-ending difference between the stored reference and an autocrlf checkout addressed? [Edge Case, research.md R4]
- [x] CHK020 Is the planted-entry failure path specified so the check proves it can fail? [Coverage, Spec §FR-006, US2/AC2]

## Non-Functional Requirements

- [x] CHK021 Are the offline rules (no provider, no network, 0 USD, no shell) stated? [Non-Functional, Spec §FR-007, Contract]
- [x] CHK022 Is determinism specified down to excluded content (dates, paths, timings, hosts)? [Non-Functional, Spec §FR-003]

## Dependencies and Assumptions

- [x] CHK023 Is the dependency on the command table version (regenerate on table changes) recorded? [Assumption, Spec §Assumptions]
- [x] CHK024 Is the reliance on the help JSON equalling the in-process table justified by an existing test? [Dependency, research.md R2]
