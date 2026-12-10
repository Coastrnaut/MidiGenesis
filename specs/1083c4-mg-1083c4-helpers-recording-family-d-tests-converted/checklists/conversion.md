# Conversion Requirements Checklist: MG-1083c4 helpers and recording step

**Purpose**: Unit tests for the requirements of the family D conversion (requirements quality, not implementation)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfies the criterion; it does not mean the work is done.

## Assertion Map Completeness

- [x] CHK001 - Is a one-to-one map required from every old recording-step assertion to a new id? [Completeness, Spec §FR-002]
- [x] CHK002 - Does the spec say which side (compiled or residual) each mapped assertion lives on? [Clarity, Spec §FR-002, Key Entities]
- [x] CHK003 - Is the source of every expected value restricted (hand-written or the run's own files)? [Clarity, Spec §FR-003]
- [x] CHK004 - Is it stated how assertions not reachable by any mutant are recorded? [Coverage, Spec §FR-004]

## Side-by-side and Mutant Proof

- [x] CHK005 - Is the order "proof before the old file is reduced" stated as a requirement? [Completeness, Spec §FR-004]
- [x] CHK006 - Is a mutant defined precisely enough to be built the same way twice? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the agreement criterion (same verdict per test, 100%) measurable? [Measurability, Spec §SC-003]
- [x] CHK008 - Is it specified how the baseline-comparison assertions are proven when runner mutants cannot change the baseline? [Coverage, Spec §Clarifications]
- [x] CHK009 - Is it required that mutants never touch the live runner file? [Consistency, Spec §FR-009, §FR-008]

## Residual Justification

- [x] CHK010 - Is the reason the in-process parts stay Python stated (no CLI for the functions, subject is the runner)? [Clarity, Spec §Input, §FR-005]
- [x] CHK011 - Is the residual's location, interface and census class specified? [Completeness, Spec §FR-005, §Clarifications]
- [x] CHK012 - Is the retirement trigger of the residual and of research.r7_helpers named (an MG id)? [Completeness, Spec §FR-007, Assumptions]
- [x] CHK013 - Is it specified that the residual reuses the same planted run instead of a second dry run? [Coverage, Spec §Edge Cases]

## Census and Record Updates

- [x] CHK014 - Are the census, family D map, slice plan, MG-965 reconciliation and honesty reasons all named as files to update? [Completeness, Spec §FR-007]
- [x] CHK015 - Is a disposition given for each of the six c4 files (recording step, helpers, planted_e93, residual_template, plant.py, oracle_runner.py)? [Coverage, Spec §FR-007]
- [x] CHK016 - Is the measurable end state of the slice plan (0 rows naming MG-1083c4, a completion comment) stated? [Measurability, Spec §SC-004, §FR-007]

## Prohibitions

- [x] CHK017 - Are registration/deviation files, frozen records, evidence_registry/frozen.json, gated specs and pinned docs excluded from change? [Completeness, Spec §FR-008]
- [x] CHK018 - Is the holdout exclusion (never read, list or hash) stated? [Completeness, Spec §FR-008]
- [x] CHK019 - Is it stated that the baseline revision comes from history and no registered input or provider is used? [Clarity, Spec §Edge Cases, §FR-008]

## Kept Test Properties

- [x] CHK020 - Are name, label, timeout, environment and pass line required unchanged for research.r7_recording_step? [Completeness, Spec §FR-001]
- [x] CHK021 - Is the exact pass line text given? [Clarity, Spec §Clarifications]
- [x] CHK022 - Is research.r7_helpers required to stay unchanged and passing? [Consistency, Spec §FR-001, §SC-001]
- [x] CHK023 - Is the failure behaviour when the planted dry run itself fails specified? [Edge Case, Spec §Edge Cases]

## Notes

- Items are reviewed against spec.md, plan.md and contracts/ before /speckit-analyze.
- Review 2026-12-10 (agent, slot-5): each item checked against spec.md (FR-001..009, SC-001..004, Clarifications, Edge
  Cases, Assumptions), plan.md and contracts/harness-cli.md; all 23 met, no spec change needed. CHK014: the honesty
  reasons keep `test_recording_step.py` (the residual stays at that path), so FR-007's "match the tree" leaves it as is.
