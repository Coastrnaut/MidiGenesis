# Track Palette Requirements Checklist: MG-410 Track palette

**Purpose**: Reviewer-owned unit tests for the requirements of stable track colours, contrast, colour-vision separation, non-colour cues and custom colours.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/palette-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 Is the single source of palette values (MG-312 tokens) stated, with an explicit prohibition on a second palette? [Completeness, Spec §FR-001]
- [ ] CHK002 Is every note state that needs a cue enumerated together with its cue? [Completeness, Spec §FR-005]
- [ ] CHK003 Are refusals for broken token documents specified? [Completeness, Spec §FR-009]
- [ ] CHK004 Is the custom-colour fallback and its user-visible report specified? [Completeness, Spec §FR-007, Clarifications]

## Requirement Clarity

- [ ] CHK005 Are contrast and colour-vision thresholds numeric and tied to named formulas? [Clarity, Spec §FR-003, §FR-004]
- [ ] CHK006 Is "label shown" quantified (minimum note width and row height)? [Clarity, Spec §FR-006]
- [ ] CHK007 Is the label ink rule defined precisely, including how context-note fills are blended? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK008 Is the precedence among outline cues (selected, locked/proposed, context) unambiguous? [Clarity, data-model]

## Requirement Consistency

- [ ] CHK009 Do the track-style rule and thresholds match the MG-312 design-system document and token file? [Consistency, Spec §FR-002]
- [ ] CHK010 Is the custom colour stored by MG-409 consistent with the per-theme acceptance rule here? [Consistency, Spec §US3]
- [ ] CHK011 Do the cue definitions agree with MG-407's selection layer (thick outline) and MG-409's context layers? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Is the reference used to validate computations independent of the code under test? [Measurability, Spec §SC-002, Clarifications]
- [ ] CHK013 Is "no state only in colour" expressed as a checkable distinctness property over all state combinations? [Measurability, Spec §SC-003]
- [ ] CHK014 Are the track-ID range and themes for the style check stated? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are tracks that share a colour (IDs 12 apart, duplicate custom colours) covered? [Edge Case, Spec §US2/AC2]
- [ ] CHK016 Are narrow notes without labels addressed with a stated fallback? [Edge Case, Clarifications]
- [ ] CHK017 Are track ID 0 and very large IDs covered? [Edge Case]

## Non-Functional Requirements

- [ ] CHK018 Is the limit of simulation (no people with colour-vision deficiency consulted) stated? [Non-Functional, Assumptions]
- [ ] CHK019 Is the high-contrast 7:1 target's scope (theme text vs note labels) explicitly reconciled? [Conflict, Assumptions]
- [ ] CHK020 Is the absence of network, persistence and privacy surface clear? [Non-Functional, Clarifications]
- [ ] CHK021 Are keyboard/screen-reader equivalents for colour information deferred to a named feature? [Accessibility, Clarifications]

## Dependencies and Assumptions

- [ ] CHK022 Is the dependency on the reference checker and the token file location documented? [Dependency, plan]
- [ ] CHK023 Is the deferral of proposal overlay drawing recorded? [Assumption]
- [ ] CHK024 Is the predecessor divergence recorded? [Dependency, Spec header]

## Notes

- Items left unchecked for the lead (Round 3 agent rule).
