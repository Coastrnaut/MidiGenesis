# Command palette Requirements Quality Checklist: MG-598

**Purpose**: Reviewer audit of the MG-598 requirements (reachability, catalogue descriptions, keyboard, safety, evidence)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer at merge).

## Requirement Completeness

- [x] CHK001 - Is "inventory command" defined precisely enough (catalogue action items plus covered actions, minus retired) to compute 100% reachability per shell? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK002 - Are requirements defined for all three entry kinds (command, panel, setting) including what each one runs? [Completeness, Spec §FR-004..FR-007]
- [x] CHK003 - Is the set of settings entries bounded (which dialogs are transient and excluded, whether menus are entries)? [Completeness, Spec §FR-007, Edge Cases]
- [x] CHK004 - Are the default routes for panels and settings documented for every case, including panels not placed yet? [Completeness, Contract §Running]
- [x] CHK005 - Is the behaviour for live commands without a catalogue item specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 - Is the description source unambiguous (help, not purpose) and is "verbatim" stated? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the category prefix defined for each kind (menu name, "Open panel", "Settings")? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "fuzzy matching" specified with ranking classes and determinism? [Clarity, Spec §FR-008, Contract §Searching]
- [x] CHK009 - Is the row and spoken text format specified so screen-reader output is testable? [Clarity, Spec §FR-011, Contract §Display]

## Requirement Consistency

- [x] CHK010 - Are FR-006 (panel entry) and FR-007 (settings entry) consistent for panels homed in a settings section? [Consistency, Spec §FR-006, §FR-007]
- [x] CHK011 - Is deduplication of show-panel commands consistent with "every inventory command reachable"? [Consistency, Clarifications, Spec §FR-003]
- [x] CHK012 - Are MG-401 behaviours (aliases, unavailable reasons, dispatch source) preserved without contradiction? [Consistency, Spec §NFR-002]

## Acceptance Criteria Quality

- [x] CHK013 - Are SC-001..SC-003 measurable as counts produced by an automated check in each shell? [Measurability, Spec §SC-001..SC-003]
- [x] CHK014 - Does the drift requirement name its oracle (the source-tree catalogue file) and stale-build detection? [Acceptance Criteria, Spec §FR-012, Assumptions]

## Scenario Coverage

- [x] CHK015 - Are unavailable-command scenarios covered for both commands and panels, with a non-empty reason? [Coverage, Spec §US2, §US3]
- [x] CHK016 - Are both shells covered by every acceptance scenario that depends on shell-specific items? [Coverage, Spec §FR-001, Edge Cases]
- [x] CHK017 - Are replacement-route scenarios (MG-597, MG-601) specified so parallel features can plug in? [Coverage, Spec §US4]

## Edge Case Coverage

- [x] CHK018 - Are no-match, unreadable catalogue, retired items and the palette listing itself addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK019 - Is "nothing stored, nothing contacted, no song change on open/search" stated and testable? [Privacy/Network, Spec §FR-013]
- [x] CHK020 - Is the Qt-free core boundary stated for catalogue parsing and building? [Architecture, Spec §NFR-001]
- [x] CHK021 - Are keyboard-only requirements complete for every palette interaction? [Accessibility, Spec §FR-010, §SC-004]
- [x] CHK022 - Are lock/revision invariants addressed (entries only run existing commands; no new mutation path)? [Human control, Plan §Thread]

## Dependencies & Assumptions

- [x] CHK023 - Are the parallel dependencies (MG-597 Panels tab, MG-601 Settings window) and their seams documented? [Dependency, Spec §Dependency]
- [x] CHK024 - Is the assumption that the catalogue's help text fits 200 characters owned by an existing check? [Assumption, Spec §NFR-003]
- [x] CHK025 - Is evidence (red/green logs, both shells) required and non-fabricated? [Evidence, Plan §Constitution]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; catalogue-driven; offscreen keyboard tests; joins to the Studio pages done by MG-596
