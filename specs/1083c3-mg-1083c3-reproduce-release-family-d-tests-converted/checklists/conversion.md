# Conversion Requirements Quality Checklist: MG-1083c3

**Purpose**: Unit tests for the requirements of the reproduce and release family D conversion (equivalence proof,
registration, census bookkeeping, protected files)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all three converted CTests and the four Python files in scope named, with the file each test ran? [Completeness, Spec §Input]
- [ ] CHK002 Is the fate of every file in scope stated (deleted, kept for other callers), including the oracle launcher helper that stays? [Completeness, Spec §FR-007, Assumptions]
- [ ] CHK003 Are the preserved registration properties listed (names, labels, timeouts, environment, pass and fail regexes, pass lines)? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK004 Are the declared differences between the tools (output folder name, timing list, run_environment and excluded_keys, citation step fields) stated as requirements rather than left implicit? [Completeness, Spec §US1, §US3, Clarifications]
- [ ] CHK005 Are the evidence-tool-only cases (run-of-record guard, run_environment listing, track labels, taken stamp) and their expected exits named? [Completeness, Spec §US1..US3]

## Requirement Clarity

- [ ] CHK006 Is "mutant" defined concretely for both the oracle-compared tests and the tracks test? [Clarity, Clarifications]
- [ ] CHK007 Is "agree" defined as equal pass/fail verdict per test on every tree? [Clarity, Spec §FR-004, §SC-003]
- [ ] CHK008 Is the source of expected values bounded (hand-written or the oracle's outputs, never the subject's)? [Clarity, Spec §FR-003]
- [ ] CHK009 Is it stated which steps run through the oracle only (setup) and which through both tools? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK010 Is the "helpers removed" requirement consistent with the helpers' converted CTests (no importer left)? [Consistency, Spec §Input, §SC-001]
- [ ] CHK011 Does the shared planted-root requirement agree with the plan's structure (no second copy)? [Consistency, Spec §FR-006, Plan]
- [ ] CHK012 Are the counts of planted cases (five assemble failures, eight check cases, six track cases) consistent across user stories and edge cases? [Consistency, Spec §US2, §US3]

## Acceptance Criteria Quality

- [ ] CHK013 Are the success criteria measurable (counts, percentages) and tied to named tests? [Measurability, Spec §SC-001..004]
- [ ] CHK014 Is a criterion given for reachable vs fixed-input-only assertion ids? [Measurability, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is the missing-oracle case specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Are load-dependent values (timing, work-folder stamps) addressed so the comparison stays deterministic? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Are the self-check scenarios (planted report byte, planted manifest byte, relabelled track document) kept as requirements? [Coverage, Spec §Edge Cases]
- [ ] CHK018 Is the byte form of planted JSON edits addressed (both tools read the same edited file)? [Edge Case, Gap]

## Protected Files and Inputs

- [ ] CHK019 Is the no-holdout rule stated (never read, list or hash the sealed folder)? [Coverage, Spec §FR-008]
- [ ] CHK020 Are registration and deviation files, frozen records, evidence_registry/frozen.json, gated specs, pinned docs and live scripts/experiments Python excluded from change? [Coverage, Spec §FR-008]

## Census Bookkeeping

- [ ] CHK021 Are all governance tables and the honesty reasons named with the change each needs? [Completeness, Spec §FR-007]
- [ ] CHK022 Is the census pass required as an acceptance criterion? [Measurability, Spec §SC-004, §US4]

## Notes

- `/speckit-implement` reads this file; the markers belong to the review step.
