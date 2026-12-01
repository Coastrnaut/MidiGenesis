# Database Scale Requirements Checklist: MG-546 Database scale

**Purpose**: Unit tests for the requirements of the large-history profile (indexes, memory, WAL, no pruning)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer).

## Requirement Completeness

- [x] CHK001 Are the history sizes and the composition of each (versions, sessions, tasks, candidates, proposals, decisions) specified? [Completeness, Clarifications]
- [x] CHK002 Is every profiled lookup named with what it returns and its limit? [Completeness, Spec §FR-002]
- [x] CHK003 Is the list of "growing tables" whose lookups must be indexed explicit? [Completeness, Clarifications]
- [x] CHK004 Are WAL samples (when, how many, after which fold) specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 Is "index queries" defined by an observable criterion (plan uses an index or primary key; no table scan or temporary sort)? [Clarity, Clarifications]
- [x] CHK006 Is "bounded memory" quantified (ratio and the sizes compared)? [Clarity, Spec §FR-005]
- [x] CHK007 Is "pruned silently" made checkable (counts, version sets, verification across reopen/fold/maintenance)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 Is the additive-index fix consistent with the history-preservation rules of AutoCreator section 5 (no deletion, no rewriting)? [Consistency, Plan]
- [x] CHK009 Is a schema version change consistent with the pinned-migration rules and existing schema tests? [Consistency, Spec §SC-004]

## Acceptance Criteria Quality

- [x] CHK010 Can SC-001..SC-003 be decided from the recorded report alone? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the upgrade of an existing (schema 6) workspace covered with unchanged rows? [Recovery, Spec §Edge Cases]
- [x] CHK012 Is a busy (unfoldable) write-ahead log reported rather than hidden? [Exception Flow, Spec §Edge Cases]

## Non-Functional: durability, revisions, privacy, regressions

- [x] CHK013 Is building restricted to the service and storage port (no direct table writes) so revision invariants hold? [Durability, Spec §FR-001]
- [x] CHK014 Are lock and revision-token semantics stated as unchanged by the migration? [Coverage, Gap]
- [x] CHK015 Are reports and temporary workspaces free of personal data and paths? [Privacy, Spec §FR-007]
- [x] CHK016 Is regression coverage of workspace, schema and recovery tests required? [Coverage, Spec §SC-004]

## Dependencies and Assumptions

- [x] CHK017 Is the dependence of query-plan text on the SQLite version recorded as a limit? [Assumption, Research]
- [x] CHK018 Is the content-size assumption (300-note song) justified and its storage effect reported? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured misses are reported as measured per the spec's met/missed contract, not hidden
