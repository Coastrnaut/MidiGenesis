# Revision Graph Requirements Quality Checklist: MG-377 Revision graph

**Purpose**: Reviewer-owned "unit tests for the requirements" of the revision graph (acyclicity, no destructive
rewrite, atomic head updates, regression, privacy, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are all graph invariants the check must verify enumerated explicitly (heads, parents, order, cycles, sequence, root, branch chains, fork points)? [Completeness, Spec §FR-006]
- [x] CHK002 Is the content-hash validation scope (which components are recomputed and compared) specified? [Completeness, Spec §FR-007]
- [x] CHK003 Are the allowed head movements (direct child, further descendant) and the refused ones (ancestor, unrelated) both defined? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 Is the rule against overwriting an existing version stated for both identity and sequence? [Completeness, Spec §FR-004]
- [x] CHK005 Are the navigation queries required by later features listed with their exact semantics (ancestor includes self, nearest common ancestor tie rule)? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 Is "acyclic" defined by an observable rule (parent saved before child) plus an independent cycle detection? [Clarity, Spec §FR-002]
- [x] CHK007 Is "nearest common ancestor" unambiguous when several best common ancestors exist? [Clarity, Clarifications]
- [x] CHK008 Is it clear that the check never repairs, deletes or rewrites anything? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK009 Are the head-advance rule and existing undo/redo/restore (which append) consistent, with no path that moves a head backwards? [Consistency, Spec §US2, §FR-010]
- [x] CHK010 Is the head-advance rule consistent with branch creation, whose first head is the fork point? [Consistency, Spec §Assumptions]
- [x] CHK011 Do the error codes in "Error states" match the finding codes in the data model? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [x] CHK012 Is each success criterion measurable as a count or percentage over named fixtures? [Measurability, Spec §SC-001..SC-005]
- [x] CHK013 Is the oracle for ancestor and common-ancestor answers independent of the implementation (hand-computed)? [Measurability, Spec §SC-005, plan "Fixture and oracle"]

## Scenario and Edge Case Coverage

- [x] CHK014 Are exception flows (failed final commit step, damaged content, missing head) specified with the expected state afterwards? [Coverage, Spec §US3, Edge Cases]
- [x] CHK015 Are the single-version workspace and the read-only workspace cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the behaviour for a future fast-forward (promotion) of a head beyond a direct child addressed or deliberately deferred? [Edge Case, Clarifications]

## Non-Functional Requirements

- [x] CHK017 Is the Qt-free, network-free placement of the model required? [Non-functional, Spec §NFR-001]
- [x] CHK018 Is snapshot consistency under a concurrent commit required? [Durability, Spec §NFR-002]
- [x] CHK019 Are privacy constraints on findings (ids and codes only, no score text, paths or credentials) stated? [Privacy, Gap -> plan Constitution Check VII]
- [x] CHK020 Is the absence of UI (so keyboard access is unchanged) stated explicitly rather than left implicit? [Accessibility, Spec §Non-goals]
- [x] CHK021 Is it stated that power-loss durability is not claimed beyond the storage engine's documented assumptions? [Honesty, plan Constitution Check VI]

## Dependencies and Assumptions

- [x] CHK022 Is the "every version reachable from some head" assumption justified (no deletion, heads only advance, branches never removed)? [Assumption, Spec §Assumptions]
- [x] CHK023 Is the decision to avoid a migration and a new storage-port listing documented with its rationale? [Dependency, research.md Decision 4]
- [x] CHK024 Is regression coverage of existing commit, restore, branch and bridge behaviour required? [Regression, Spec §FR-010]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent self-review (2026-11-30): CHK019 was a gap in the spec; the privacy rule is recorded in the plan's
  constitution check and the data model (findings carry ids and bounded detail only). CHK020 resolved by a spec
  non-goal. Items remain unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; read-only graph verification, forward-only heads, attributed metadata, durable undo, immutable named versions and non-destructive branching cross-checked against tests.
