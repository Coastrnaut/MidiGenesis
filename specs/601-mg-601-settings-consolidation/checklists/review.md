# Review Checklist: MG-601 Settings consolidation

**Purpose**: Reviewer-owned audit of requirements quality (reachability, no duplicate paths, search, binding, privacy,
keyboard, evidence)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all 28 catalogue Settings items named as the scope of reachability, with the per-section counts? [Completeness, Spec §FR-002, §SC-001]
- [x] CHK002 - Is every former settings dialog or panel listed in FR-003 traceable to a catalogue Settings item? [Traceability, Spec §FR-003]
- [x] CHK003 - Are the AI section's contents (MG-591 page, MG-588 parameters, providers, consent and budgets, transcripts) all specified? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the menu entry and its shortcut for opening Settings specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "no duplicate settings paths" defined precisely enough to be tested (one entry per item, one AI window)? [Clarity, Clarifications]
- [x] CHK006 - Is the search matching rule (case, word handling, fields searched, empty query) unambiguous? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "applied at once" stated so that no OK/Cancel rollback is expected? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Are the menu commands as secondary paths consistent with the MG-584 rule "one path per task, secondary paths allowed"? [Consistency, Clarifications]
- [x] CHK009 - Is the providers move consistent with the MG-399 dock consolidation and the one-place-at-a-time rule? [Consistency, Clarifications]
- [x] CHK010 - Is "Settings are never hidden by the level" consistent with MG-602's requirements? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001..SC-004 be measured by automated checks without manual judgement? [Measurability, Spec §SC]
- [x] CHK012 - Is the agreement between menu state and window state defined for every bound command? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are no-song, missing-command, no-match search and unknown-section cases specified with the words shown? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is classic-shell behaviour for the providers entry specified? [Coverage, Spec §Edge Cases]

## Privacy, Network and Human Control

- [x] CHK015 - Is it stated that showing the window or a section contacts no provider, and when the AI page may look for a local model? [Spec §FR-009]
- [x] CHK016 - Is it stated that the window shows or stores no credential? [Spec §NFR-002]

## Accessibility

- [x] CHK017 - Are accessible names and descriptions required for sections, entries, controls and search? [Spec §FR-010]
- [x] CHK018 - Are keyboard paths (Ctrl+, to open, Ctrl+F to search, Enter to open a result) specified? [Spec §FR-006, §FR-008]

## Dependencies, Evidence and Regression

- [x] CHK019 - Is the dependency on the MG-598 palette limited to the open-section request? [Dependency, Spec §FR-007]
- [x] CHK020 - Is regression coverage of the MG-591 AI settings wiring required? [Gap, Regression]
- [x] CHK021 - Is the need to catalogue the new Settings action and window (MG-584 rule 6) recorded? [Gap, Plan §Project Structure]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; catalogue-driven; offscreen keyboard tests; joins to the Studio pages done by MG-596
