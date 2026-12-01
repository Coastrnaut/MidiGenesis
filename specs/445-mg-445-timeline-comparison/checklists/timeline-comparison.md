# Requirements Quality Checklist: MG-445 Timeline comparison

**Purpose**: Reviewer audit of the MG-445 requirements (clear before/after, synchronized scroll, no accidental branch mutation, offline, keyboard access, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated items are left unchecked for the lead (autonomous run: depth standard, audience
reviewer).

## Requirement Completeness

- [x] CHK001 Are the selectable versions (branch heads, main history, legacy file) and the defaults specified? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 Are all difference kinds enumerated (tracks, notes, sections, chords, key, tempo, metre)? [Completeness, Spec §FR-005]
- [x] CHK003 Is the content of the before/after labels (name and token) specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 Is "synchronized" defined exactly (same zoom and tick range after every change, both directions)? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK005 Is the cell placement of added, removed and changed notes unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the overlay's non-colour encoding (+, -, ~ with counts) specified? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK007 Is the read-only requirement consistent between FR-006, US3 and the edge cases (failed reads keep the previous comparison)? [Consistency]
- [x] CHK008 Are side-by-side and overlay modes held to the same difference list? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK009 Can "no accidental branch mutation" be verified objectively (heads, version count, checkpoint, open song, undo depth)? [Measurability, Spec §SC-003]
- [x] CHK010 Are hand-computed oracle differences required for SC-002? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK011 Are unknown refs, different lengths, different metres and one-sided tracks covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is legacy mode without a saved file covered? [Exception, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Is the no-network requirement explicit? [Security, Spec §FR-008]
- [x] CHK014 Are keyboard reachability and accessible before/after descriptions required? [Accessibility, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK015 Is it stated that merge/restore are out of scope? [Assumption, Spec §Assumptions]
- [x] CHK016 Is reuse of the existing timeline view (no second timeline authority) stated? [Dependency, Plan §Summary]

## Notes

- No gaps requiring spec changes were found in this pass.
- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; non-overwriting templates, shared region-lock check, read-only overlay and comparison and the large-fixture phase gate cross-checked against tests.
