# CLI Contract Checklist: Offline-lane song from the studio CLI (MG-1715)

**Purpose**: Check the quality of the requirements for `studio song create --lane offline --out-dir` before tasks
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality to be met; it says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Is every accepted value of `--lane` named, and the error code for any other value given? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all three skipped provider stages named, each with the rule that it carries a reason? [Completeness, Spec §FR-003]
- [ ] CHK003 Are both output file names and their exact content (which plan text, which song) specified? [Completeness, Spec §FR-004, Clarifications]
- [ ] CHK004 Is the documentation of the new options (schema and CLI reference) required? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is `stages_run` defined precisely, including resumed flows? [Clarity, Spec §FR-003, Edge Cases]
- [ ] CHK006 Is "no outbound connection" stated in terms the test can observe (no provider attempt, `calls` 0, offline plan source)? [Clarity, Spec §SC-001, Assumptions]
- [ ] CHK007 Is it clear whether `--provider offline` counts as a provider under the lane? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the `--out-dir` rules match the CLI's existing output rules (existing folder, outside the project, `--overwrite`)? [Consistency, Edge Cases, research R3]
- [ ] CHK009 Is the lane block's absence without `--lane` consistent with the byte-identity requirement? [Consistency, Spec §FR-006, Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are the refusals (bad lane value, provider under the lane, `--out-dir` with `--out`/`--plan-out` or before generate) each given an exit code and the guarantee that nothing is saved? [Coverage, Spec §US2, §SC-003]
- [ ] CHK011 Is the agreement between `song.mgl` and `song.mid` stated as a measurable check? [Measurability, Spec §SC-002, §US1-3]

## Dependencies and Assumptions

- [ ] CHK012 Is the assumption that the studio CLI has no network code recorded, with how the test stands in for a socket probe? [Assumption, research R2]
