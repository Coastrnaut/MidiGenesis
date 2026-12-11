# Conversion Requirements Quality Checklist: MG-1083c2

**Purpose**: Unit tests for the requirements of the run-entry family D conversion (equivalence proof, registration,
census bookkeeping, protected files)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all three converted CTests and the four Python files in scope named, with the file each test ran? [Completeness, Spec §Input]
- [x] CHK002 Is the fate of every file in scope stated (deleted, kept as fixture, kept for other callers)? [Completeness, Spec §FR-007, Edge Cases]
- [x] CHK003 Are the preserved registration properties listed (names, labels, timeouts, RUN_SERIAL, environment, fixture requirement, pass and fail lines)? [Completeness, Spec §FR-001]
- [x] CHK004 Are the declared differences between old and new runners (volatile setup ids, run_environment block, runner-run command, broken frozen.json exit) stated as requirements rather than left implicit? [Completeness, Spec §US1, Clarifications]
- [x] CHK005 Are the new-only cases and their expected exits named? [Completeness, Spec §US1, §US2]

## Requirement Clarity

- [x] CHK006 Is "mutant" defined concretely (which file is changed, how the oracle is pointed at it)? [Clarity, Clarifications]
- [x] CHK007 Is "agree" defined as equal pass/fail verdict per test on every tree? [Clarity, Spec §FR-004, §SC-003]
- [x] CHK008 Is the source of expected values bounded (hand-written or the oracle's outputs, never the subject's)? [Clarity, Spec §FR-003]
- [x] CHK009 Is the oracle for the wording check (row O5) named and its form stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK010 Is the "planted analyses stay Python" rule consistent with the "Python harness removed" success criterion? [Consistency, Spec §Edge Cases, §SC-001]
- [x] CHK011 Do the shared plant-port requirement and the "runner harness keeps passing" requirement agree with the plan's structure? [Consistency, Spec §FR-006, Plan]
- [x] CHK012 Are the check counts and test count consistent between spec, plan and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Are the success criteria measurable (counts, percentages) and tied to named tests? [Measurability, Spec §SC-001..004]
- [x] CHK014 Is a criterion given for reachable vs fixed-input-only assertion ids? [Measurability, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK015 Is the missing-oracle case (MG_R7_ORACLE_RUNNER absent) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the planted root inside another checkout addressed (git diagnostic reads only its own repository)? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are the self-check scenarios (planted byte difference, planted extra attribute) kept as requirements? [Coverage, Spec §Edge Cases]

## Protected Files and Inputs

- [x] CHK018 Is the no-holdout rule stated (never read, list or hash out/r6-holdout)? [Coverage, Spec §FR-008]
- [x] CHK019 Are registration and deviation files, frozen records, evidence_registry/frozen.json, gated specs, pinned docs and live scripts/experiments Python excluded from change? [Coverage, Spec §FR-008]

## Census Bookkeeping

- [x] CHK020 Are all four governance tables named with the change each needs? [Completeness, Spec §FR-007]
- [x] CHK021 Is the census pass required as an acceptance criterion? [Measurability, Spec §SC-004, §US4]

## Notes

- `/speckit-implement` reads this file; the markers belong to the review step.
- Review 2026-12-10 (before analyze): 21/21 met after one spec fix: CHK004 found the rendering test's declared
  runner-run.json `command` difference unstated; US2 now names it and its manifest.json hash as declared differences.
