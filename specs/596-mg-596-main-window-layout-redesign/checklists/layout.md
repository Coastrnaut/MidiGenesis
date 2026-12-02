# Layout Requirements Quality Checklist: Main window layout redesign (MG-596)

**Purpose**: Unit tests for the requirements of the four Studio task pages (reviewer, before merge)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the work is done.
Items are left unchecked for the lead. Depth: standard; audience: reviewer (PR).

## Requirement Completeness

- [x] CHK001 - Are the default panels of every page at both levels specified in one table? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK002 - Is the home of every managed dock either a page or the Panels tab documented, with no dock left without a home? [Completeness, Gap]
- [x] CHK003 - Are the Create page's AI-first and offline elements and their order specified? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the documentation updates (keyboard reference, capability map, UX inventory, catalogue fields) enumerated? [Completeness, Spec §FR-010]
- [x] CHK005 - Is the page API for later features specified with refusal cases? [Completeness, Spec §FR-009, contracts/studio-pages-api.md]

## Requirement Clarity

- [x] CHK006 - Is "no primary workflow depends on the View menu" defined by an objective test (checker rule plus GUI path)? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK007 - Is it clear which Review section Ctrl+4 opens when History is current? [Clarity, Spec §FR-002]
- [x] CHK008 - Is "mirror" for View > Panels defined (still works, not a primary path)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK009 - Are the page keys consistent between spec, catalogue, keyboard reference and the IA document? [Consistency]
- [x] CHK010 - Do the page homes in the page table match the catalogue homes, with every deviation (panels shown on two pages) explained? [Consistency, Spec §FR-004]
- [x] CHK011 - Is the owner decision on Ctrl+Tab reflected wherever the IA document says Ctrl+0? [Conflict, Spec header]

## Acceptance Criteria Quality

- [x] CHK012 - Is every page x level combination covered by a measurable layout criterion? [Measurability, Spec §SC-003]
- [x] CHK013 - Is the switching invariant (song, revision, selection, locks, transport) measurable during playback? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are migration requirements defined for saved Round 3 workspace values and dock states? [Coverage, Edge Cases, Clarifications]
- [x] CHK015 - Are requirements stated for docks missing in a session (Library without database)? [Edge Case]
- [x] CHK016 - Are read-only song and folded-area cases addressed? [Edge Case, Spec Edge Cases]
- [x] CHK017 - Is the no-connection state of the Create page's AI card specified in words? [Coverage, Spec US1-3]

## Non-Functional Requirements

- [x] CHK018 - Are keyboard-only access and accessible names required for page tabs and the Create card? [Accessibility, Spec §FR-011]
- [x] CHK019 - Is it required that showing a page or panel contacts no provider (offline default)? [Privacy/Network, Spec US1-2]
- [x] CHK020 - Is the Qt-free core boundary for the page model stated? [Constraint, Spec §FR-012]
- [x] CHK021 - Is human control kept (Compose with AI requires agreement before any request)? [Human control, Spec US1-2]
- [x] CHK022 - Are prior regression suites (classic shell, parity, keyboard journey, accessibility gate) named as required evidence? [Coverage, Spec §FR-008, plan.md]

## Dependencies and Assumptions

- [x] CHK023 - Are the dependencies on MG-592 (AI flow), MG-586 (start screen) and the later MG-597..602 seam documented? [Dependency]
- [x] CHK024 - Is the assumption that pages are views over the five workspaces recorded as reversible? [Assumption, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-02: requirement present in spec.md and traced in tasks.md/tests
