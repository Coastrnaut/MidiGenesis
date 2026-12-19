# Shared Read Route Checklist: MG-2057 MCP score reader reads draft branches

**Purpose**: Unit tests for the requirements of the shared read route (draft branches, route equality, refusals, read-only, unchanged output)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the shared handler both routes must use named explicitly? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the branch kinds that must be readable (main, draft, alternative) stated? [Completeness, Spec §FR-002, Key Entities]
- [x] CHK003 - Is the default branch when none is named specified? [Completeness, Spec §FR-001, US1 scenario 2]
- [x] CHK004 - Are the exact fields compared between the two routes listed? [Completeness, Spec §FR-004, SC-002]

## Requirement Clarity

- [x] CHK005 - Is "song route" defined so a reader knows which command-line path is meant? [Clarity, Assumptions]
- [x] CHK006 - Is "MCP score reader" bounded so the session `score.*` tools are clearly out of scope? [Clarity, Assumptions]
- [x] CHK007 - Is the actor and grant of an MCP read stated? [Clarity, Spec §FR-001, Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the unchanged output fields in FR-003 match the contract's field list? [Consistency, Spec §FR-003, contracts/song-read-draft.md]
- [x] CHK009 - Is the source of the summary consistent with the source of the score text? [Consistency, Spec §FR-005a]

## Acceptance Criteria Quality

- [x] CHK010 - Can "the draft's content" be checked objectively (which notes, which track)? [Measurability, Spec §SC-001]
- [x] CHK011 - Does the named test have a stated failure condition matching the ledger's fail text? [Measurability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the unknown-branch refusal specified for both routes, with nothing written? [Coverage, Spec §FR-005, Edge Cases]
- [x] CHK013 - Is reading from a read-only workspace addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the read-never-writes rule stated for every branch, including main? [Coverage, Spec §FR-006, US1 scenario 3]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Are the Qt-free and offline constraints stated? [Non-Functional, Assumptions, plan Technical Context]
- [x] CHK016 - Is it stated that no metric, CHART, tool or grant changes? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
