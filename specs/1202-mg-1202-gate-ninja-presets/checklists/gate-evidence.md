# Gate Evidence Integrity Checklist: Gate on Ninja + sccache presets (MG-1202)

**Purpose**: Unit tests for the requirements: manifest compatibility, parity strictness, refusals, invocation rule
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact position and condition of the new manifest key specified, including when it is absent? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the content, order, line format and missing-file marker of pins-digest.txt specified? [Completeness, Spec §FR-004]
- [x] CHK003 - Are all refusal conditions of the parity comparison listed (revision, dirty, failed step, family on each side)? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the behaviour of the recorded-gate check for Ninja-family manifests specified, positive and negative? [Completeness, Spec §FR-013]
- [x] CHK005 - Is the invocation rule (gate run from a checkout at the candidate commit) a stated requirement with its reason? [Completeness, Spec §FR-011]
- [x] CHK006 - Is the precondition (one VS gate passed with the Ninja merge) cited with commit and manifest path? [Completeness, Spec §Background]

## Requirement Clarity

- [x] CHK007 - Is "golden test" defined in testable terms? [Clarity, Spec §Assumptions, §FR-008]
- [x] CHK008 - Is "final result" of a test with a rerun defined (which line wins)? [Clarity, Spec §Edge Cases]
- [x] CHK009 - Is "host default family" defined for each host? [Clarity, Spec §FR-001, Data Model]
- [x] CHK010 - Is the source of the committed pinned files (git at the shared revision, not a working tree) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 - Do the manifest requirement and the existing key-order guarantee agree (default manifests unchanged)? [Consistency, Spec §FR-001, §SC-004]
- [x] CHK012 - Are install, stage, cpack and zip-check consistently kept on the VS family across spec, plan and contracts? [Consistency, Spec §FR-003]
- [x] CHK013 - Are functional requirement ids unique and in order? [Consistency, Spec §Requirements]

## Acceptance Criteria Quality

- [x] CHK014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: SC-003 counts 10 of 10; N13 and N14 in tests/governance/gate_family_parity_test.cmake:233-237) - Is each difference class of the parity comparison matched by a counted negative in the success criteria? [Measurability, Spec §SC-003, §SC-006] (reader ae11, 2026-12-23: wrong, SC-003 counted 7 of 10 classes; repaired to 10 of 10, negatives N13 and N14 written (T020); for a second look)
- [x] CHK015 - Are the report's verdict lines and exit codes specified so a script can read the result? [Measurability, Contracts §family-parity-cli]

## Scenario & Edge Case Coverage

- [x] CHK016 - Is the case of an older VS run folder without a pins digest covered, and is the weaker evidence labelled? [Coverage, Spec §US2-6, §FR-007]
- [x] CHK017 - Is a test step present in only one of the two runs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is resume with a different family addressed? [Exception Flow, Spec §FR-002]
- [x] CHK019 - Is a flaky-on-one-side test addressed (counted by final result, but reported)? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies & Assumptions

- [x] CHK020 - Are the tooling constraints stated (standard CMake and git, no Python, no network, no holdout path)? [Non-Functional, Spec §FR-010]
- [x] CHK021 - Is the out-of-scope self re-run from the pinned commit named as a separate backlog item? [Assumption, Spec §Background]
- [x] CHK022 - Is the assumption that the ledger tools read manifest keys by name stated, with the one tool that needs a change named? [Assumption, Spec §Assumptions]
- [x] CHK023 - Are runtime bounds for the parity run stated? [Non-Functional, Plan §Technical Context]

## Notes

- `/speckit-implement` reads checklist state; the reviewer owns the markers.
