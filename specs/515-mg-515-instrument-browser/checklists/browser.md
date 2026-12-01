# Browser Requirements Quality Checklist: MG-515 Instrument browser

**Purpose**: Reviewer-owned audit of the quality of the requirements for search, audition (no stuck notes), undoable program change, workspace seam and accessibility
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged that a requirements-quality criterion is satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are the search fields (name, family, number) and the matching rule (every word, case-insensitive) specified? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 Are all the ways an audition ends (new audition, stop, another owner, play-out) enumerated? [Completeness, Spec §FR-003]
- [x] CHK003 Is the workspace seam (what "revisioned" means before MG-327) documented? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK004 Is "no stuck notes" made measurable (silent samples after each end condition, a silent render tail)? [Clarity, Spec §SC-002]
- [x] CHK005 Is the audition length defined? [Clarity, Clarifications]
- [x] CHK006 Is it clear which channel an audition uses for a drum-channel track? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Is the program-change rule consistent with the MG-294 preview's "Apply program" (locks) and the track panel's program spin box? [Consistency, Gap]
- [x] CHK008 Is the use of the shared transport owner kind consistent with MG-512 (instrument preview owner)? [Consistency, Plan]

## Acceptance Criteria Quality

- [x] CHK009 Are the search fixture expectations and the "exactly one undo step" criterion objectively measurable? [Measurability, Spec §SC-001, SC-003]

## Scenario and Edge Case Coverage

- [x] CHK010 Are empty results, a no-op apply, a locked track, a drum track and out-of-range inputs covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 Is behaviour specified when the document changes while the browser is open (track list refresh)? [Coverage, Spec §Edge Cases]

## Non-Functional

- [x] CHK012 Are accessible names and keyboard operation (Enter to audition) required for every control? [Accessibility, Spec §FR-006]
- [x] CHK013 Is the absence of timbre claims (names only) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but never changes the markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; single transport ownership, exact tempo map fixture, visible fallback, undoable program change and export-vs-preview mixer semantics cross-checked against tests.
