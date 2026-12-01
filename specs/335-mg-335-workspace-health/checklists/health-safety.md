# Health Safety Requirements Checklist: MG-335 Workspace health

**Purpose**: Reviewer-owned unit tests for the health requirements (refuse before writing, history unchanged,
sticky failures and recheck, actionable messages, read-only causes, read-only health check, honest simulation).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated unchecked (Standard depth, reviewer audience).

## Requirement Completeness

- [x] CHK001 - Are all conditions that refuse a write enumerated (integrity, unknown integrity, low space, sticky failure, read-only)? [Completeness, Spec §FR-003]
- [x] CHK002 - Are the reported fields of a health report listed (integrity, last commit, space and margin, read-only cause, writes allowed)? [Completeness, Spec §FR-001]
- [x] CHK003 - Is each issue code paired with a message and an action? [Completeness, Spec §FR-002]
- [x] CHK004 - Are all write paths of the command line named as guarded? [Coverage, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is the safety margin quantified and its override specified? [Clarity, Spec §FR-005]
- [x] CHK006 - Are "sticky" errors listed by code and is the recheck rule defined? [Clarity, Spec §Clarifications]
- [x] CHK007 - Are the read-only causes distinguished in the report? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the exit codes of `health` agree with the MG-332 code table? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is "unknown integrity refuses writes" consistent with "unknown free space allows writes"? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Is "history unchanged" measurable (version list and head token before and after)? [Measurability, Spec §SC-002]
- [x] CHK011 - Is "health check does not modify" measurable by byte comparison? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is recovery after freeing space specified (recheck then writes allowed)? [Recovery, Spec §US3 AC3]
- [x] CHK013 - Is the case of the integrity check failing to run covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is a damaged file that cannot be opened at all distinguished from one that opens but fails integrity? [Gap]

## Non-Functional

- [x] CHK015 - Is it explicit that disk-full is simulated (probe and injected failure) and not proven on a real full drive? [Honesty, Spec §Assumptions]
- [x] CHK016 - Is the cost of the full integrity check bounded to command start rather than every save? [Performance, Spec §Clarifications]
- [x] CHK017 - Is Qt-free availability of the model and guard stated? [Architecture, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK018 - Are the reused codes of the storage adapter (disk_full, io, corrupt, permission) named as the inputs? [Dependency, Spec §Clarifications]
- [x] CHK019 - Are non-goals (repair, backups, studio banners) explicit? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but never changes markers; the lead reviews.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; locked writes, non-destructive import with hash roundtrip, rebuildable index, guarded writes and architecture rules cross-checked against the CLI/process tests.
