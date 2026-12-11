# Conversion Equivalence Checklist: Op family D Python test converted (MG-1083c1)

**Purpose**: Validate that the requirements for converting tests/r6/r7/op_check.py are complete, clear and verifiable
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all four CTests to be converted named, with the properties that must stay (names, labels, timeouts, environment, fixture requirement, pass and fail lines)? [Completeness, Spec §FR-001]
- [x] CHK002 Is the one-to-one assertion map required, with its location and columns defined? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK003 Are the self-checks of each case ("the comparison catches a planted difference") listed as assertions to keep? [Completeness, Spec §Edge Cases]
- [x] CHK004 Are the census, family D, slice plan and MG-965 reconciliation updates each specified? [Completeness, Spec §FR-006]
- [x] CHK005 Is the planted runner root's construction specified (as plant.py --write-root, no binaries, no git) and its equality with the old root required? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 Is "mutant" defined concretely (what is copied, what is changed, how both sides are pointed at it)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the output comparison rule unambiguous (CRLF read as LF; standard error skipped only on exit 1 of the oracle)? [Clarity, Spec §US1]
- [x] CHK008 Are the expected-value sources stated (hand-written constants or the oracle's outputs, never the evidence tool)? [Clarity, Spec §FR-003]
- [x] CHK009 Is the transcript re-serialization rule (sorted keys, no spaces, non-ASCII escaped) stated so re-linked hashes are reproducible? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 Do FR-004 and SC-003 agree on what agreement means (same verdict per case on the baseline and every mutant) and on the treatment of ids no mutant can reach? [Consistency, Spec §FR-004, §SC-003]
- [x] CHK011 Is the oracle described the same way in the spec, plan and research (pre-MG-963 studio.py of the export, two path lines re-pointed)? [Consistency, Spec §FR-005, research.md R2]
- [x] CHK012 Do the plan's registration conditions match the old ones (Qt hosts for plan/transcript/replay; evidence tool and Python for new-experiment)? [Consistency, Spec §Edge Cases, plan.md]

## Acceptance Criteria Quality

- [x] CHK013 Are the success criteria countable (4 of 4 tests, 100% of assertions mapped, 100% agreement)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 Are the evidence logs that prove the criteria named (assertion map, old/new runs, mutation log, root comparison)? [Measurability, quickstart.md]

## Scenario and Edge Case Coverage

- [x] CHK015 Is the failure when MG_R7_ORACLE_RUNNER is missing, and when `--bin` is missing for a host case, specified? [Coverage, Spec §Clarifications, contracts/harness-cli.md]
- [x] CHK016 Are the session privacy rules (no credential prefix, no absolute local path, session.json key allow-list) carried over as requirements? [Coverage, Spec §US1 scenario 2]
- [x] CHK017 Are the three planted replay copies and their expected outcomes specified? [Coverage, Spec §US1 scenario 3]
- [x] CHK018 Are the five lint rules and three lint files specified as hand-written expectations? [Coverage, Spec §US2 scenario 2]

## Constraints, Dependencies and Assumptions

- [x] CHK019 Are the prohibitions stated (no registration, deviation, frozen, pinned, gated-spec or live experiment Python change; no holdout read, list or hash)? [Constraint, Spec §FR-007]
- [x] CHK020 Are the retained dependencies and why they stay documented (plant.py other callers; freeze.py and run_experiment.py live; the oracle export built by its setup test)? [Assumption, Spec §Assumptions]

## Notes

- Reviewed by the slice agent before analyze, as CLAUDE.md requires; `/speckit-implement` reads these markers.
