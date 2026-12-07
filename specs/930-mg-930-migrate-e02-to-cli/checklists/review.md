# Requirements Review Checklist: E02 migration (MG-930)

**Purpose**: Unit tests for the requirements of the E02 equivalence migration (frozen computation, recorded inputs,
no-peek inputs, failure paths, constants, old test, pinned behaviours, condition 9)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Are all old E02 run files (ablations, realisations, raw table, pairs, offtarget, redteam, result) named as outputs that must stay byte-identical? [Completeness, Spec §FR-007, User Story 1]
- [ ] CHK002 - Are all the old studio call kinds (cards, compile, snapshot, adherence, metrics, swap adherence) and the new declared calls listed? [Completeness, Spec §FR-005, Clarifications]
- [ ] CHK003 - Are all five MG-909 refusal reasons and their order specified for the analysis? [Completeness, Spec §FR-006]
- [ ] CHK004 - Are every R6-127 method of the E02 row (wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Mann-Whitney AUC) placed in a requirement? [Completeness, Spec §FR-007]
- [ ] CHK005 - Is the list of registered constants for describe complete (including segmentation parameters and red-team thresholds)? [Completeness, Spec §FR-008]
- [ ] CHK006 - Are the deliverables of the equivalence report (inputs, classes, per-field verdicts, failure records, census, code-identity fields, path-map rows including segment_notes) enumerated? [Completeness, Spec §FR-012]

## Requirement Clarity

- [ ] CHK007 - Is "short plain script" quantified (50-120 lines) and its forbidden content named? [Clarity, Spec §FR-001]
- [ ] CHK008 - Is "within tolerance" bounded to the reproduction-rules Track B values and to floating-point order only? [Clarity, Spec §FR-011, Clarifications]
- [ ] CHK009 - Is the oracle revision defined without ambiguity? [Clarity, Clarifications]
- [ ] CHK010 - Is E02's not_run case defined concretely? [Clarity, Clarifications]
- [ ] CHK011 - Is "notes-only segmentation equal to segment_notes.py" tied to measurable outputs (score, boundaries, labels) and the registered parameters? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK012 - Is the O10 "same calls" requirement consistent with the added studio calls (declared call plan)? [Consistency, Spec §FR-005, Clarifications]
- [ ] CHK013 - Are the status names in ablations.json consistent between the spec (not_ablatable) and the new command's not_applicable? [Consistency, Spec §Edge Cases, research.md]
- [ ] CHK014 - Do the user stories, FRs and SCs use the same input class names (D, S, P, I)? [Consistency, Spec §FR-011, SC-002]

## Acceptance Criteria Quality

- [ ] CHK015 - Are the success criteria measurable with counts or percentages (fields different = 0; 3 of 3 failure paths; 5 refusals)? [Measurability, Spec §SC-002..SC-004]
- [ ] CHK016 - Does each pinned behaviour of the E02 row map to its own test requirement? [Acceptance Criteria, Spec §FR-010, SC-005]
- [ ] CHK017 - Are the CTest names that prove the feature stated? [Acceptance Criteria, Spec §FR-015]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are exception flows (crash/timeout, uncompilable, no sections, no S3 pair, sources absent) each specified with the old record text? [Coverage, Spec §Edge Cases]
- [ ] CHK019 - Is the planted extra or reordered call scenario covered? [Coverage, Spec §FR-005, SC-003]
- [ ] CHK020 - Is the small-sample MDE note case covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and No-Peek

- [ ] CHK021 - Are the forbidden inputs (registered mode, holdout, backup, sealed briefs) and the S-estimate reporting ban stated? [Coverage, Spec §FR-011]
- [ ] CHK022 - Is the class I limit (intermediates only, no statistic) stated for the R6-004 songs? [Clarity, Spec §FR-011, User Story 2]
- [ ] CHK023 - Is a run-size or time bound given for the equivalence runs? [Non-Functional, Clarifications, Plan §Technical Context]

## Constants, Overrides and Old Test (B1, B2)

- [ ] CHK024 - Is the override mode's visibility (result and manifest) and its refusal in registered mode specified, each with a planted case? [Completeness, Spec §FR-009, SC-004]
- [ ] CHK025 - Is the old test change restricted to the load path with no assertion edits? [Clarity, Spec §FR-010]

## Dependencies and Assumptions

- [ ] CHK026 - Are the predecessor features and the rule "implement only once they are on main" documented? [Dependency, Spec §Assumptions]
- [ ] CHK027 - Is condition 9 (real-captured fixtures, key-presence check) specified? [Completeness, Spec §FR-013]
- [ ] CHK028 - Is the frozen-text rule (entry text, rules, registry, decision rules, pre-run rows; freeze --check) stated? [Completeness, Spec §FR-014]

## Notes

- Evaluate each item against spec.md, plan.md, research.md and contracts/ before /speckit-analyze.
