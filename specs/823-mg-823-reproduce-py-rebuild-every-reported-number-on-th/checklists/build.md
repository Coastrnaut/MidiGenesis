# Build Requirements Quality Checklist: reproduce

**Purpose**: Unit tests for the requirements of `evidence.py reproduce` (build check, re-run, re-render, tolerance
classes, outcomes and exit codes) before tasks and implement.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text to meet the item. Evaluated by the feature agent at the lead's
request right after generation; notes name fixes made for items that failed on first reading.

## Requirement Completeness

- [x] CHK001 - Are the fields the build check compares listed, and is binary sha256 explicitly excluded? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 - Is it stated that the build check happens before any entry runs? [Completeness, Spec §FR-002, §US4]
- [x] CHK003 - Is it stated that the re-run never reuses a committed result? [Completeness, Spec §FR-003, §US1-2]
- [x] CHK004 - Are the files compared named (result.json, manifest.json, claim-table.md, tables/*.md)? [Completeness, Spec §FR-005]
- [x] CHK005 - Are report contents listed (outcome, first difference, differences, timing, volatile count, counts, class lists, build check)? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is the timing class an explicit, frozen list including the runner's spellings and per-stage durations? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the volatile class defined by reference to one existing definition plus path and time strings? [Clarity, Spec §FR-005, Plan §Design 5]
- [x] CHK008 - Is "the first difference" well defined by a stated comparison order? [Clarity, Spec §FR-006] (fixed: order added to FR-006)
- [x] CHK009 - Is what a difference names (where, path or line, committed and rebuilt value) stated? [Clarity, Spec §US2, Data model]

## Requirement Consistency

- [x] CHK010 - Do exit codes agree across FR-006, edge cases and the CLI contract (0, 5, 5, 2, 3)? [Consistency, Spec §FR-006, Contract] (fixed: non-empty run folder and re-run tool failure added to the edge cases)
- [x] CHK011 - Does the E46 rule agree between the timing class and the rendered-file comparison? [Consistency, Spec §FR-005, §Edge Cases] (fixed: edge case for E46 lines in rendered files)
- [x] CHK012 - Is "never writes a committed file" consistent with re-rendering (shadow root, not the real root)? [Consistency, Spec §FR-004, §FR-008, Plan §Design 4]

## Acceptance Criteria Quality

- [x] CHK013 - Can each of the four outcomes be produced on planted roots and measured by exit code and outcome word? [Measurability, Spec §US1-US4]
- [x] CHK014 - Are SC-002 and SC-003 stated as 100% / always on planted changes? [Measurability, Spec §SC-002, §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are results missing on either side (committed but not rebuilt, rebuilt but never committed) covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the pre-MG-826 state (no committed claim table or tables) covered? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Is the pre-MG-769 state (no record, no build folder) covered with its exit code? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Are volatile-field changes covered as ignored and counted? [Coverage, Spec §US3-2]

## Non-Functional Requirements

- [x] CHK019 - Is the offline rule (no provider, no network, 0 USD, recorded data only) stated? [Coverage, Spec §FR-008, Clarifications]
- [x] CHK020 - Is it stated that out/ caches are never read? [Coverage, Spec §FR-003, §FR-008]

## Dependencies and Assumptions

- [x] CHK021 - Are the MG-769 record and the MG-826 real run documented as dependencies? [Dependency, Spec §Divergence note, §Assumptions]
- [x] CHK022 - Is the determinism assumption (only timing and volatile fields may vary) stated with its evidence source? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
