# Command Parity Checklist: Every question of the merge window has a command option

**Purpose**: Review the quality of the requirements that map the merge window's questions to command options
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is every question of the window listed with its answers and its command option? [Completeness, Spec §What the window asks today, §FR-001]
- [x] CHK002 - Are both command lines named for every option? [Completeness, contracts/merge-options.md]
- [x] CHK003 - Is the window's default answer (keep current) given a command form? [Completeness, Spec §Clarifications]
- [x] CHK004 - Is the report change (`answered`) specified with its order and presence rule? [Completeness, Spec §FR-006, data-model.md]

## Requirement Clarity

- [x] CHK005 - Are the formats of `--bars` and `--answers` defined precisely (separators, bar origin, inclusive ends, swapped ends)? [Clarity, data-model.md]
- [x] CHK006 - Is "the same scope as the window" defined by the window's own rule (tick range, chords and sections)? [Clarity, Spec §FR-002, research.md]
- [x] CHK007 - Is the conflict key the same text the report prints? [Clarity, research.md]

## Requirement Consistency

- [x] CHK008 - Do the refusal codes agree between spec, contract and data model? [Consistency, Spec §FR-003, contracts/merge-options.md]
- [x] CHK009 - Is the rule "plan and lock questions allow only keep current" kept for command answers? [Consistency, Spec §Clarifications]
- [x] CHK010 - Is the musical-clash approval applied to answered merges as to others? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK011 - Does each window question have exactly one acceptance case? [Measurability, Spec §SC-001]
- [x] CHK012 - Is "stores the same song" measurable (same stored score)? [Measurability, Spec §SC-002, §User Story 3]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are partly answered merges, unknown keys, duplicate keys and disallowed choices covered? [Coverage, Spec §User Story 2, §Edge Cases]
- [x] CHK014 - Are dry runs with answers covered (nothing written)? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is behaviour without the new options stated as unchanged? [Coverage, Spec §FR-007]

## Safety and Guard Rail

- [x] CHK016 - Is it stated that answers are parameters and never prompts, and that refused cases write nothing? [Safety, plan.md, Spec §SC-003]
- [x] CHK017 - Are promotion and the MCP tools explicitly out of scope? [Scope, Spec §Clarifications]
- [x] CHK018 - Is the assumption that chart commands and the Music lane do not merge recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
