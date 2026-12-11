# Check Requirements Checklist: governance.no_round_wording

**Purpose**: Unit tests for the requirements of MG-1185 (ratchet rules, failure output, shared allow-list, planted fixtures, base revision, research areas)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [ ] CHK001 - Is the ratchet file's path named in the spec, not left to another feature? [Completeness, Spec §FR-003, Assumptions]
- [ ] CHK002 - Does FR-001 cover both counts the ratchet holds (lines and paths), as the Clarifications say? [Consistency, Spec §FR-001, Clarifications]
- [ ] CHK003 - Is the command and mode the check runs (`mg_repo_check round-wording --check`) named? [Completeness, Spec §FR-001]
- [ ] CHK004 - Is the behaviour for an area present in the tree but missing from the ratchet file specified? [Gap, Edge Case]
- [ ] CHK005 - Are exit codes for pass, over-ratchet failure and bad rules or ratchet file specified? [Gap, Exception Flow]

## Requirement Clarity

- [ ] CHK006 - Is "new lines first" defined by a stated rule that needs no second inventory? [Ambiguity, Spec §FR-004, US2]
- [ ] CHK007 - Is the base revision's source in gates, CI and locally stated as an input the CTest entry receives? [Clarity, Assumptions, Spec §FR-003]
- [ ] CHK008 - Is the case of a base revision without the ratchet file (first introduction) specified? [Edge Case, Gap]
- [ ] CHK009 - Is the stale allow-list row warning's output and effect on the exit code stated? [Clarity, Edge Cases]
- [ ] CHK010 - Is "may rewrite it only to measured lower values" precise about adding rows and raising values? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK011 - Does FR-006 refer to the shared allow-list by its current file names (research-* and engineering-* union)? [Consistency, Spec §FR-006]
- [ ] CHK012 - Does the edge case "kept by allow-list rows (`this-inventory`)" match the reasons MG-1184 publishes? [Consistency, Edge Cases]
- [ ] CHK013 - Does the edge case "the reason must be one of the frozen-record reasons" agree with MG-1184's published reason list? [Conflict, Edge Cases]
- [ ] CHK014 - Are the area names in the ratchet the same as MG-1184's FR-003 areas, including `docs/lab` for research? [Consistency, Spec §FR-007, US3]

## Acceptance Criteria Quality

- [ ] CHK015 - Is SC-002 measurable with a named source of "measured live counts"? [Measurability, Spec §SC-002]
- [ ] CHK016 - Do the planted fixtures of FR-008 cover every acceptance scenario of US1 and US2? [Coverage, Spec §FR-008]
- [ ] CHK017 - Is the exact hint text ("ratchet can be lowered: <area> <old> -> <new>") and the "0 live round matches" text fixed? [Measurability, Spec §FR-005, US2]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are renames in the same change covered (old path gone, new path checked)? [Coverage, Edge Cases]
- [ ] CHK019 - Is the research area's acceptance tied to the same counts as MG-1184's inventory? [Coverage, Spec §US3]
- [ ] CHK020 - Is holdout exclusion stated? [Coverage, Spec §FR-010]

## Non-Functional Requirements

- [ ] CHK021 - Is a run-time bound stated for the real-tree check? [Gap, Non-Functional]
- [ ] CHK022 - Is the read-only rule stated with its one exception (`--lower-ratchet`)? [Clarity, Spec §FR-010]

## Dependencies and Assumptions

- [ ] CHK023 - Is the dependency on MG-1184 (matcher, allow-list, registration-paths) stated? [Dependency, Spec §FR-001]
- [ ] CHK024 - Is research's edit right on the ratchet (only its docs/lab row) stated against the shared-folder ownership rule? [Assumption]
