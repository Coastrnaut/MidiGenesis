# Focus Traversal Requirements Checklist: MG-528

**Purpose**: Unit tests for the MG-528 requirements (no keyboard traps, logical order, pane jumping, visible focus)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied; it does not mean the implementation is done. Generated unchecked; audience reviewer, depth standard.

## Requirement Completeness

- [x] CHK001 - Is "trap" defined precisely (one Tab or Shift+Tab press fails to move focus) and is the set of scanned controls specified (window plus three dialogs)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the region order defined for the default layout and also as a rule for rearranged docks? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 - Are text areas and item views both covered by Tab-handling requirements? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the focus indicator quantified (width, colour source) for custom canvases? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "front panel of a stack" defined unambiguously for tabbed docks? [Clarity, Clarifications]
- [x] CHK006 - Is "contiguous run" defined for the region order acceptance? [Clarity, Spec §US2 scenario 1]

## Requirement Consistency

- [x] CHK007 - Is binding F6/Shift+F6 consistent with MG-527, which reserved those keys? [Consistency, Spec §NFR-002]
- [x] CHK008 - Do the edge cases for floating docks agree with FR-004 wrap-around behaviour? [Consistency, Spec §Edge Cases, FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-005 each measurable by automated evidence with stated counts? [Measurability, Spec §SC]
- [x] CHK010 - Is it explicit which checks are automated and which (Narrator) belong to MG-540? [Measurability, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are hidden, closed and floating panels addressed? [Coverage, Spec §Edge Cases, US2 scenario 3]
- [x] CHK012 - Is the loss of literal tab entry in text areas documented as a deliberate, reversible choice? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the "no context change on focus" requirement scoped to dialogs, workspace and playback? [Coverage, Spec §FR-006]
- [x] CHK014 - Are dynamically rebuilt panel children (track rows) covered by the ordering rule? [Coverage, Gap]

## Non-Functional, Privacy and Invariants

- [x] CHK015 - Is it stated that no song data, playback logic or network is touched and nothing is persisted? [Assumption, Spec §NFR-001, Clarifications]
- [x] CHK016 - Are regression obligations to the MG-302 inventory, MG-309 map and MG-527 key map stated? [Coverage, Spec §NFR-002]

## Dependencies and Evidence

- [x] CHK017 - Is the divergence from MG-526 and the concurrent playback work recorded? [Dependency, Spec header]
- [x] CHK018 - Is "across workspaces" reconciled with the single current workspace by an explicit assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; keymap conflicts, focus regions and label naming policy cross-checked against the GUI tests after merging with MG-512..516.
