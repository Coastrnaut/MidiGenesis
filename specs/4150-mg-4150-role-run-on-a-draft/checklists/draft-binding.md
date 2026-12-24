# Draft Binding Checklist: studio role run on a draft (MG-4150)

**Purpose**: Unit tests for the requirements on what a role run reads, its refusals, its notes and the unchanged main behaviour
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the default branch (no `--branch`) stated, with what stays unchanged? [Completeness, Spec §FR-001, FR-006] (reader ae11, 2026-12-23)
- [x] CHK002 - Are the fields of `read` and the runs that carry it (dry, real, failed) named? [Completeness, Spec §FR-002, Key Entities] (reader ae11, 2026-12-23)
- [x] CHK003 - Is the refusal of an unknown branch given with code, exit and timing (before any provider call)? [Completeness, Spec §FR-004] (reader ae11, 2026-12-23)
- [x] CHK004 - Is the draft note's exact sentence and where it appears stated? [Completeness, Spec §FR-005, Clarifications] (reader ae11, 2026-12-23)

## Requirement Clarity

- [x] CHK005 - Is "the version read" defined as the head when the tools were built? [Clarity, Spec §Clarifications] (reader ae11, 2026-12-23)
- [x] CHK006 - Is "a role that proposes changes" defined without ambiguity (the role profile's proposing flag)? [Clarity, Spec §US4] (reader ae11, 2026-12-23)
- [x] CHK007 - Is it clear which events carry `read_from` and which do not? [Clarity, Spec §FR-003] (reader ae11, 2026-12-23)

## Requirement Consistency

- [x] CHK008 - Do `main_head`/`main_unchanged` (unchanged) and `read` (new) not contradict each other on a draft run? [Consistency, Spec §Edge Cases] (reader ae11, 2026-12-23)
- [x] CHK009 - Is "note, not refusal" for proposing roles consistent across user story, FR-005 and Clarifications? [Consistency] (reader ae11, 2026-12-23)

## Acceptance Criteria Quality

- [x] CHK010 - Does each AC have a named planted fault in FR-007 and the quickstart? [Measurability, Spec §FR-007] (reader ae11, 2026-12-23)
- [x] CHK011 - Are SC-001..SC-004 countable from the tests' output? [Measurability, Spec §SC] (reader ae11, 2026-12-23)

## Scenario and Edge Case Coverage

- [x] CHK012 - Are `--branch main`, a song opened with `--input` and a draft changed during the run covered? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23)
- [x] CHK013 - Is a draft whose head cannot be read as a song covered? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23)

## Non-Functional, Constraints and Dependencies

- [x] CHK014 - Are offline, mock/replay only, no resend and 0 USD stated? [Assumption, Spec §Assumptions] (reader ae11, 2026-12-23)
- [x] CHK015 - Is the dependency on the MG-1955 library binding and its existing test stated? [Dependency, Spec §Assumptions] (reader ae11, 2026-12-23)
- [x] CHK016 - Is it stated which song kinds are covered (every song with branches in a project; `--input` songs have only main)? [Coverage, Spec §Assumptions] (reader ae11, 2026-12-23)
- [x] CHK017 - Is it stated that the MGL schema and grammar are not changed? [Assumption, Spec §Assumptions] (reader ae11, 2026-12-23)

## Notes

- `/speckit-implement` reads these markers and does not change them.
