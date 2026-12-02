# Panel help Requirements Quality Checklist: MG-599

**Purpose**: Reviewer audit of the MG-599 requirements (catalogue-driven help, empty states, test, accessibility, safety)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer at merge).

## Requirement Completeness

- [x] CHK001 - Is "panel" defined so that every dock and every dock tab of both shells is in scope? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is the help source for each panel defined, including panels whose catalogue owner is a covering item (classic AI setup)? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Are empty-state classifications required for every catalogued panel, including "never empty" with a reason? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the help button's behaviour defined before MG-605 exists? [Completeness, Clarifications, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 - Is "purpose and when to use it" mapped unambiguously to the catalogue help text? [Clarity, Spec §Assumptions]
- [x] CHK006 - Are the empty conditions (no workspace, no notes, no stored songs) and their primary actions stated precisely? [Clarity, Clarifications]
- [x] CHK007 - Is "at most one primary action" consistent with panels that have no useful action (status panels)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Does "no duplicated text" stay consistent with empty-state reasons that are not catalogue text? [Consistency, Spec §NFR-001, §Assumptions]
- [x] CHK009 - Are the help-line placement requirements consistent with keeping dock structure and saved layouts (MG-402/MG-534)? [Consistency, Spec §NFR-002]
- [x] CHK010 - Is the shared component contract consistent with what MG-596/597 need for Panels-tab anchors? [Consistency, Spec §US4, §FR-008]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-003 measurable as counts produced by an automated check in both shells? [Measurability, Spec §SC-001..SC-003]
- [x] CHK012 - Does the drift requirement name its oracle (catalogue file in the source tree) and the failure cases (no help, different text, unclassified)? [Acceptance Criteria, Spec §FR-007]

## Scenario Coverage

- [x] CHK013 - Are dynamic tabs (Roles rebuild, workspace-hosted pages) covered by the tab-help requirement? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are the transitions out of an empty state (song loaded, workspace opened) specified? [Coverage, Spec §FR-006]
- [x] CHK015 - Is the case of a panel not yet placed in the window addressed (skipped, reported, must carry help once placed)? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [x] CHK016 - Are an unknown catalogue id, an unreadable catalogue and consolidated placeholder docks addressed? [Edge Case, Spec §Edge Cases, §US4]

## Non-Functional Requirements

- [x] CHK017 - Are keyboard reachability and screen-reader names specified for the help line, help button and empty-state action? [Accessibility, Spec §FR-003, §FR-004, §SC-004]
- [x] CHK018 - Is "stores nothing, contacts nothing, changes no song" stated for help and empty states? [Privacy/Network, Spec §FR-009]
- [x] CHK019 - Is it stated that primary actions only run existing commands (no new mutation path, locks and approvals unchanged)? [Human control, Spec §FR-009]
- [x] CHK020 - Is non-colour presentation of the empty state and disabled action required? [Accessibility, Spec §FR-004, §US2]

## Dependencies & Assumptions

- [x] CHK021 - Are MG-598 (catalogue model), MG-596/597 (anchors) and MG-605 (reference) dependencies documented with their seams? [Dependency, Spec §Dependency]
- [x] CHK022 - Is evidence required as automated, non-fabricated logs, with regression suites for dock layout named? [Evidence, Plan §Testing]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; catalogue-driven; offscreen keyboard tests; joins to the Studio pages done by MG-596
