# Requirements Quality Checklist: MG-913 corpus commands

**Purpose**: Unit tests for the requirements of the studio corpus commands (equivalence, holdout safety, privacy, CLI contract, testability)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Equivalence with corpus.py

- [x] CHK001 - Is every corpus.py command in scope mapped to a studio command, with the out-of-scope ones (holdout unseal, attributes --write) named? [Completeness, Spec §FR-001, §FR-005, Out of scope]
- [x] CHK002 - Is the reference for "equal" defined per output (JSON key equality for results, byte equality for written files)? [Clarity, Spec §FR-003, §FR-015]
- [x] CHK003 - Is the record order of `corpus read` defined unambiguously? [Clarity, Spec §FR-004]
- [x] CHK004 - Are the known differences from corpus.py (defaults relative to --root, check-only attributes) listed? [Completeness, Spec §Assumptions]
- [x] CHK005 - Is the evidence log of the oracle run named, with the inputs by class it must record? [Traceability, Spec §Assumptions, §FR-013]
- [x] CHK006 - Is the path-map obligation (condition 2) for the moved functions stated? [Gap]
- [x] CHK007 - Is rounding of ratios specified so values compare equal to Python's? [Clarity, Spec §FR-015]

## Holdout safety (condition b)

- [x] CHK008 - Is it stated which files holdout-verify may read and that out/r6-holdout and the backup are never opened, listed, copied or hashed? [Completeness, Spec §FR-007, §FR-008]
- [x] CHK009 - Is the refusal for a root or path naming the holdout defined with its exit code and its timing (before any read)? [Clarity, Spec §Edge Cases, §FR-008]
- [x] CHK010 - Is the test obligation "no path under out/r6-holdout is touched" measurable? [Measurability, Spec §SC-005]
- [x] CHK011 - Are the recorded LLM data restricted to I-intermediate comparisons (counts, no outcomes)? [Consistency, Spec §FR-013]

## Privacy and redaction

- [x] CHK012 - Are the canary strings and the refusal message content (record and field only) specified? [Clarity, Spec §FR-006, US2]
- [x] CHK013 - Is it stated that no reply, prompt, plan or message text is copied into any output? [Completeness, Spec §Input, §FR-006]
- [x] CHK014 - Is the git process launch bounded (read-only, fixed arguments, no shell, only after an unseal record)? [Clarity, Spec §Clarifications, §FR-007]

## CLI contract and error codes

- [x] CHK015 - Is every failure class mapped to one exit code (2, 3, 4, 5, 7) with its error code family? [Completeness, Spec §FR-010, contracts/corpus-cli.md]
- [x] CHK016 - Are option conflicts (--check with --out, --write) defined? [Edge Case, Spec §FR-003, US4]
- [x] CHK017 - Is the output-exists behaviour for --out/--json-out/--md defined? [Edge Case, Spec §FR-010]
- [x] CHK018 - Are both hosts, the catalog, the action audit and the client api block named as deliverables? [Completeness, Spec §FR-001, §FR-014]
- [x] CHK019 - Is the output free of absolute paths, clock and host values? [Clarity, Spec §FR-011]

## Testability and coverage

- [x] CHK020 - Does each user story have Given/When/Then scenarios and an independent test? [Coverage, Spec §User Stories]
- [x] CHK021 - Are the five CTest names and the governance check named with their pass conditions? [Measurability, Spec §SC-005, §FR-012]
- [x] CHK022 - Is the planted second reader for the governance check defined as a required failing case? [Coverage, Spec §FR-012, §SC-004]
- [x] CHK023 - Is the behaviour on a checkout without the local recorded sources specified (skip with reason)? [Edge Case, Spec §Edge Cases]
- [x] CHK024 - Is the performance expectation quantified? [Measurability, Spec §SC-006]
- [x] CHK025 - Are all seven holdout verdicts and both malformed/unreadable exits covered by scenarios? [Coverage, Spec §US3, §SC-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
