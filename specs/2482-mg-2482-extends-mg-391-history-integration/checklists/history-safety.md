# History Safety Checklist: History keeps a rejected alternate available, and shows the same history after a refresh

**Purpose**: Requirements-quality review of MG-2482 (rejected alternate availability, confirmed-only cleanup, presentation equality, refresh, refused changes, planted controls)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Are all points at which the rejected alternate must still be available listed (rejection, reopen, later edits, undo/redo, export and import)? [Completeness, Spec §FR-001, US1]
- [x] CHK002 - Is "available" defined by loadable music with the original content fingerprint, not only by a listed entry? [Clarity, Spec §FR-001]
- [x] CHK003 - Are requirements for the rejected mark after import, including reinstatement there, stated? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the only permitted removal path (previewed, confirmed cleanup) stated, with unconfirmed and wrong-code attempts removing nothing? [Completeness, Spec §FR-004, US1/AC4]

## Requirement Clarity

- [x] CHK005 - Is "identical history" defined per view (description, comparison, search) with an exact comparison form? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 - Is "refresh" defined, covering both a reopen and a view brought up to date across a change? [Clarity, Spec §Clarifications, FR-006]
- [x] CHK007 - Is the source of the rejected mark (the latest rejection or reinstatement record) stated unambiguously? [Clarity, Spec §FR-002, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the import comparison scope (alternate fingerprint, mark, comparison) consistent with the import adding its own record? [Consistency, Spec §Clarifications]
- [x] CHK009 - Do the rejected-mark rules avoid pinning the alternate against cleanup, consistent with FR-004? [Consistency, Spec §FR-002, FR-004]

## Acceptance Criteria Quality

- [x] CHK010 - Are success criteria countable (number of steps, views, searches, planted controls)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 - Is each acceptance test required to fail on a planted revert of the behaviour it guards? [Measurability, Spec §FR-008, SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are refused changes after a reopen (stale approval, locked note) required to leave every view unchanged? [Coverage, Spec §FR-007, US2/AC3]
- [x] CHK013 - Is a new change after a reopen required to appear in every view at once? [Coverage, Spec §FR-006, US2/AC2]
- [x] CHK014 - Are reject/reinstate/reject sequences, a search matching only the alternate and a comparison with a later version covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Are offline, no-provider and temporary-folder constraints stated? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the dependency on MG-509 reject and retain and on MG-391 behaviour (stale refusal, locks, atomic commits) named? [Dependency, Spec §Assumptions]
- [x] CHK017 - Is the test-only scope bounded, with the rule for a gap found (smallest fix, named)? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
