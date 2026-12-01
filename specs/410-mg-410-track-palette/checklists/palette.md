# Track Palette Requirements Checklist: MG-410 Track palette

**Purpose**: Reviewer-owned unit tests for the requirements of stable track colours, contrast, colour-vision separation, non-colour cues and custom colours.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/palette-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Is the single source of palette values (MG-312 tokens) stated, with an explicit prohibition on a second palette? [Completeness, Spec §FR-001]
- [x] CHK002 Is every note state that needs a cue enumerated together with its cue? [Completeness, Spec §FR-005]
- [x] CHK003 Are refusals for broken token documents specified? [Completeness, Spec §FR-009]
- [x] CHK004 Is the custom-colour fallback and its user-visible report specified? [Completeness, Spec §FR-007, Clarifications]

## Requirement Clarity

- [x] CHK005 Are contrast and colour-vision thresholds numeric and tied to named formulas? [Clarity, Spec §FR-003, §FR-004]
- [x] CHK006 Is "label shown" quantified (minimum note width and row height)? [Clarity, Spec §FR-006]
- [x] CHK007 Is the label ink rule defined precisely, including how context-note fills are blended? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK008 Is the precedence among outline cues (selected, locked/proposed, context) unambiguous? [Clarity, data-model]

## Requirement Consistency

- [x] CHK009 Do the track-style rule and thresholds match the MG-312 design-system document and token file? [Consistency, Spec §FR-002]
- [x] CHK010 Is the custom colour stored by MG-409 consistent with the per-theme acceptance rule here? [Consistency, Spec §US3]
- [x] CHK011 Do the cue definitions agree with MG-407's selection layer (thick outline) and MG-409's context layers? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Is the reference used to validate computations independent of the code under test? [Measurability, Spec §SC-002, Clarifications]
- [x] CHK013 Is "no state only in colour" expressed as a checkable distinctness property over all state combinations? [Measurability, Spec §SC-003]
- [x] CHK014 Are the track-ID range and themes for the style check stated? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK015 Are tracks that share a colour (IDs 12 apart, duplicate custom colours) covered? [Edge Case, Spec §US2/AC2]
- [x] CHK016 Are narrow notes without labels addressed with a stated fallback? [Edge Case, Clarifications]
- [x] CHK017 Are track ID 0 and very large IDs covered? [Edge Case]

## Non-Functional Requirements

- [x] CHK018 Is the limit of simulation (no people with colour-vision deficiency consulted) stated? [Non-Functional, Assumptions]
- [x] CHK019 Is the high-contrast 7:1 target's scope (theme text vs note labels) explicitly reconciled? [Conflict, Assumptions]
- [x] CHK020 Is the absence of network, persistence and privacy surface clear? [Non-Functional, Clarifications]
- [x] CHK021 Are keyboard/screen-reader equivalents for colour information deferred to a named feature? [Accessibility, Clarifications]

## Dependencies and Assumptions

- [x] CHK022 Is the dependency on the reference checker and the token file location documented? [Dependency, plan]
- [x] CHK023 Is the deferral of proposal overlay drawing recorded? [Assumption]
- [x] CHK024 Is the predecessor divergence recorded? [Dependency, Spec header]

## Notes

- Items left unchecked for the lead (Round 3 agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scene/viewport/layer/palette contracts cross-checked against the oracle tests and MG-312 tokens.
