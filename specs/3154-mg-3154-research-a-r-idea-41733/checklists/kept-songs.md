# Kept Songs Checklist: Songs of earlier runs stay, and the song index says where each came from

**Purpose**: Validate that the requirements are complete and clear enough to build from
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text was reviewed and found good. It doesn't mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all writers of kept songs named? [Completeness, Spec §Clarifications]
- [ ] CHK002 Is it said which files belong to an earlier run? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is a requirement stated for each of the four index columns? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "unchanged" measurable, for the list of files as well as their bytes? [Measurability, Spec §SC-001, §Clarifications]
- [ ] CHK005 Is the expected name of a second song under a taken name clear? [Clarity, Spec §User Story 2]

## Scenario and Edge Case Coverage

- [ ] CHK006 Is the case of two runs at the same time covered? [Coverage, Spec §User Story 1]
- [ ] CHK007 Is the case of a song without a model covered? [Edge Case, Spec §User Story 3]
- [ ] CHK008 Is the case of a model name that a file name can't hold covered? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK009 Is it stated that no request leaves the computer? [Assumption, Spec §FR-001]
