# Review Checklist: MG-600 Review hub

**Purpose**: Reviewer-owned audit of requirements quality (reachability, keyboard, invariants, privacy, evidence)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all 46 catalogue items homed on Review assigned to exactly one section and route? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the seven sections, their order and keys fully listed? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the hosted views enumerated, including the Timeline comparison panel that no menu reaches today? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the Ctrl+5 History request specified as a single request independent of the page container? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "step" defined precisely enough to be counted objectively (what counts, what does not)? [Clarity, Spec §FR-003, Assumptions]
- [x] CHK006 - Is the treatment of panel-internal confirmations (Reset choices, Send again, promote confirmation) stated? [Clarity, Assumptions]
- [x] CHK007 - Is the letter-key scope (only while the action bar has focus) unambiguous relative to menu mnemonics? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK008 - Is the move-not-copy rule consistent with the owner decision on the Panels tab and with MG-399 dock moves? [Consistency, Spec §FR-006, §FR-007]
- [x] CHK009 - Is the Simple-level reveal rule consistent between the edge cases and the clarifications? [Consistency, Spec §Edge Cases]
- [x] CHK010 - Do the section labels match the catalogue and the MG-584 Review wireframe wording? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Is SC-001 (46/46 within 2 steps) measurable from the catalogue without manual judgement? [Measurability, Spec §SC-001]
- [x] CHK012 - Is the keyboard-only criterion stated with a pointer-event count? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are no-song, disabled-command and view-taken-elsewhere states specified with words shown? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is the behaviour of approvals actions with no selected row specified? [Coverage, Clarifications]
- [x] CHK015 - Is behaviour after another song is opened (rebuilt views) addressed? [Coverage, Gap]

## Invariants, Human Control and Privacy

- [x] CHK016 - Is it stated that showing Review and switching sections changes no song, revision, selection, lock or transport? [Spec §FR-010, §SC-003]
- [x] CHK017 - Is it stated that decisions stay person-only durable inbox decisions with lock and stale checks unchanged? [Spec §FR-005]
- [x] CHK018 - Is the no-provider-contact rule stated for the hub? [Spec §FR-010]
- [x] CHK019 - Is the stored view preference limited to non-musical, non-secret data? [Spec §FR-012]

## Accessibility

- [x] CHK020 - Are accessible names and descriptions required for every section, view and action? [Spec §FR-009, §SC-004]
- [x] CHK021 - Is a non-colour requirement stated for states (disabled reasons, placeholders)? [Spec §NFR-003]

## Dependencies, Evidence and Regression

- [x] CHK022 - Is the dependency on MG-596 (page container) and the fallback seam report documented? [Dependency, Spec §Divergences]
- [x] CHK023 - Is it required that existing composer, compare and roles behaviour stay covered by their current tests? [Gap, Regression]
- [x] CHK024 - Is test-first evidence (red log) and the no-usability-claim limit stated? [Evidence, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; catalogue-driven; offscreen keyboard tests; joins to the Studio pages done by MG-596
