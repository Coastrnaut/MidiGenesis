# Selector Requirements Quality Checklist: MG-514 Instrument preview selector

**Purpose**: Reviewer-owned audit of the quality of the requirements for the source choice, rights, visible fallback, no downloads and accessibility
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged that a requirements-quality criterion is satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 Are all three sources defined, with their default and their persistence location? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Is the full fallback matrix (source × FluidSynth state) specified, including the banner wording class for each cell? [Completeness, Spec §SC-001, Data model]
- [ ] CHK003 Are the rights fields shown for the configured SoundFont and for the approved list enumerated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "visible" fallback defined (a banner with text, not colour alone, and when it is hidden)? [Clarity, Spec §FR-003, Plan]
- [ ] CHK005 Is the difference between a neutral "not configured" note and a fallback warning under Automatic stated? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK006 Is Automatic consistent with the existing MG-294 behaviour, so that existing tests stay valid? [Consistency, Spec §Dependency]
- [ ] CHK007 Are the rights statements consistent with the no-legal-clearance-claim policy (recorded approvals only)? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are a missing library, a missing SoundFont, an invalid SoundFont, an old or incomplete library and an unapproved SoundFont each covered? [Coverage, Spec §Edge Cases]
- [ ] CHK009 Are an unknown stored source value and duplicate approvals covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is the effect of a source change on already rendered audio specified? [Coverage, Spec §FR-006]

## Non-Functional

- [ ] CHK011 Is "no downloads, no network" stated as a requirement with a verification path? [Security, Spec §FR-005, SC-004]
- [ ] CHK012 Is "oscillator loads no external library" stated measurably? [Measurability, Spec §SC-002]
- [ ] CHK013 Are accessible names and keyboard reachability required for every new control? [Accessibility, Spec §FR-007]

## Dependencies and Evidence

- [ ] CHK014 Is it stated that the substitute library is never reported as FluidSynth evidence and that real checks are owner-run? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but never changes the markers.
