# Requirements Review Checklist: Track C equivalence report (MG-962)

**Purpose**: Requirements-quality review of the 42-entry report, M-4 deviations, the path-map gate, research
conditions 5 and 10, the OK-line rule, inputs and registration
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation
is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Are all 42 entries enumerated by id, matching equivalence-checklist.md section 2? [Completeness, Spec §FR-002]
- [x] CHK002 Are the row fields enumerated (features, log, inputs and classes, compared files, counts, float_order proofs, failure paths, pinned tests, revisions, verdict)? [Completeness, Spec §FR-002]
- [x] CHK003 Are the shared proofs (stats parity and draw order, generator independence, pinned paths, condition (a) behaviours) required? [Completeness, Spec §FR-005]
- [x] CHK004 Is the realise-variant identity per entry required? [Completeness, Spec §FR-006]
- [x] CHK005 Is condition 10 stated in full per entry (classes from the emitter with file:line, old defaults kept, exit 5 naming key and file, fix-and-rerun, every old silent default listed)? [Completeness, Spec §FR-007]
- [x] CHK006 Is condition 5 required per entry (old raise to technical_failure map)? [Completeness, Spec §FR-008]
- [x] CHK007 Is the path-map consolidation and the research-commit gate required? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK008 Are the conditions that forbid a `pass` verdict listed exhaustively? [Clarity, Spec §FR-003]
- [x] CHK009 Is "migrated entry" defined for the check? [Clarity, Clarifications]
- [x] CHK010 Is the handling of unmigrated or failed entries defined (deviation, helpers kept by MG-965)? [Clarity, Clarifications, Edge Cases]
- [x] CHK011 Is what the check verifies (row-level facts, log existence only) distinguished from what research verifies (row against log)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK012 Is the check extension consistent with MG-960's check (same script, name, regexes, planted copies kept)? [Consistency, Spec §FR-012, §FR-013, Plan]
- [x] CHK013 Do the plan's wave-to-entry map and the spec's 42-entry list agree? [Consistency, Plan, Spec §FR-002]
- [x] CHK014 Does the predecessor list in round7-plan.md (one feature per wave) agree with the requirement that every wave's logs exist? [Conflict, Spec Assumptions]

## Acceptance Criteria Quality

- [x] CHK015 Is the OK-line rule stated with all eight planted copies required to fail? [Acceptance, Spec §FR-013]
- [x] CHK016 Are success criteria countable (42/42 rows, 0 pending, 8/8 planted, 0 holdout references)? [Measurability, Spec §SC-001..SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 Are E46 timing, E42/E13 class I, float_order and multi-feature entries covered? [Edge Case, Spec Edge Cases]
- [x] CHK018 Is a log naming a forbidden input covered (deviation, check fails, path not repeated)? [Edge Case, Spec Edge Cases]

## Safety and Registration

- [x] CHK019 Is the inputs rule stated, with no estimate on S or I inputs and no holdout path text? [Safety, Spec §FR-010]
- [x] CHK020 Is the registration rule stated with `freeze --check` OK among research's checks? [Registration, Spec §FR-011]
- [x] CHK021 Is the check bounded (only round7 docs and scripts/experiments folder names; no build, Python, git, network, out/)? [Constraint, Spec §FR-014]

## Dependencies and Assumptions

- [x] CHK022 Are research-owned files (path map, deviation log) stated as propose-only for engineering? [Assumption, Spec Assumptions]
- [x] CHK023 Is "no comparison rerun" stated? [Assumption, Spec Assumptions]

## Notes

- Review 2026-12-07: 23/23 met after two fixes. CHK008: FR-003 now lists the condition 10 and condition 5 gaps as
  pass blockers. CHK018: FR-012 now applies MG-960's holdout-text rule to the report file. CHK014: the plan's
  one-feature-per-wave predecessor list is kept; the spec waits for every wave (lead decision, reported).
