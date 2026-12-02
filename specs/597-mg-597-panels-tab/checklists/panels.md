# Panels Tab Requirements Quality Checklist (MG-597)

**Purpose**: Unit tests for the Panels tab requirements (reviewer, before merge)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the work is done.
Items are left unchecked for the lead. Depth: standard; audience: reviewer (PR).

## Requirement Completeness

- [x] CHK001 - Is the set of panels that must be anchored defined by one source (catalogue items with a Panels group)? [Completeness, Spec §FR-003]
- [x] CHK002 - Are the texts shown on top of an open panel (name, purpose, help) and their source specified? [Completeness, Spec US1-2]
- [x] CHK003 - Are all ways a panel goes back to its page enumerated? [Completeness, Spec §FR-005, §FR-009]
- [x] CHK004 - Is the anchor API for later features specified with refusal cases? [Completeness, Spec §FR-010, contracts/panels-tab-api.md]

## Requirement Clarity

- [x] CHK005 - Is "moves it there" defined as the same panel with its state, not a copy? [Clarity, Spec §FR-004]
- [x] CHK006 - Is the behaviour of a tab anchor (whole dock content, tab in front) stated unambiguously? [Clarity, Spec US2-3]
- [x] CHK007 - Is it clear what happens to Studio docks while Panels is in front and on return? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 - Is the switch key consistent (Ctrl+Tab) across spec, catalogue, IA document and keyboard reference? [Consistency, Spec §FR-012]
- [x] CHK009 - Are the move semantics consistent with the owner decision and the IA document's anchoring rules? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Is "every catalogued panel anchored" measurable as a count against the catalogue? [Measurability, Spec §SC-001]
- [x] CHK011 - Is the switching invariant measurable while playing (song, revision, selection, transport, page)? [Measurability, Spec §SC-003]
- [x] CHK012 - Is "docks come back exactly" stated as set equality? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is the missing-dock case (Library without database) specified in words without moving anything? [Edge Case, Spec Edge Cases]
- [x] CHK014 - Is closing the window with a held panel addressed so saved layouts stay valid? [Recovery, Spec Edge Cases]
- [x] CHK015 - Are page keys and show commands from the Panels tab specified? [Coverage, Spec §FR-008, Clarifications]
- [x] CHK016 - Is persistence across restarts explicitly decided? [Coverage, Clarifications]

## Non-Functional Requirements

- [x] CHK017 - Are accessible names and keyboard operation required for the tab bar, the panel list and the placeholder? [Accessibility, Spec §FR-001]
- [x] CHK018 - Is it required that opening a panel contacts no provider? [Privacy/Network, Spec Edge Cases]
- [x] CHK019 - Is the classic shell explicitly excluded? [Regression, Spec §FR-011]
- [x] CHK020 - Are the regression suites (parity, keyboard map/journey, accessibility gate) named as evidence? [Coverage, plan.md]

## Dependencies and Assumptions

- [x] CHK021 - Is the dependency on MG-596 (pages, embedded catalogue, page table) documented? [Dependency]
- [x] CHK022 - Is the single-held-panel assumption recorded as reversible? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-02: requirement present in spec.md and traced in tasks.md/tests
