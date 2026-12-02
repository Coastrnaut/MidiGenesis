# Professional Workflow Requirements Checklist: MG-554 Professional workflow

**Purpose**: Unit tests for the requirements of the scripted expert journey (layered edits, region request, compare, export)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer). `/speckit-implement` reads checklist
state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Are all six scope items (layered edits, shortcuts, select region, request change, compare, export) mapped to journey steps? [Completeness, Spec §FR-002..FR-006]
- [x] CHK002 Is the song precondition (track count, origin) specified? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK003 Are the acceptance conditions named with their evidence? [Completeness, Spec §FR-007, Data model]

## Requirement Clarity

- [x] CHK004 Is "shared revision" defined by an observable chain property (branch, parent, committed token)? [Clarity, Clarifications]
- [x] CHK005 Is "inactive-track change" defined by a comparison rule (stable ids, before/after each edit)? [Clarity, Clarifications]
- [x] CHK006 Is the treatment of a refused comparison (plan detachment versus other refusals) unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 Are the region request and export requirements consistent with "no version added" across spec and plan? [Consistency, Spec §SC-003, Plan]
- [x] CHK008 Is the active-track rule consistent with AutoCreator section 4 (hit testing restricted to the active track)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-001..SC-004 be decided from the recorded report alone? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK010 Is the case "no note of the active track visible" covered with a defined recovery (fit)? [Coverage, Spec §Edge Cases]
- [x] CHK011 Are both comparison outcomes (allowed, refused because the plan is detached) covered? [Coverage, Plan §Design]

## Edge Case Coverage

- [x] CHK012 Are unexpected dialogs, network objects and the missing candidate panels (gap) addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Is keyboard use (accelerators) measured separately from pointer use? [Accessibility, Spec §FR-007]
- [x] CHK014 Is the export folder location and its privacy (no personal paths in the report) specified? [Privacy, Spec §Assumptions]

## Dependencies & Assumptions

- [x] CHK015 Is the dependence on the composer panels docked by MG-465 and the comparison panels of MG-511 stated? [Dependency, Plan]

## Notes

- 15 items, all unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted journeys and recorded-evidence tooling; owner-pending items listed as pending; release on hold
