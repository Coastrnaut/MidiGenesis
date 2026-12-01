# Region Instructions Requirements Quality Checklist: MG-453

**Purpose**: Reviewer audit of the MG-453 requirements (payload scope shown, no unrelated edits, locks, durability, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all instruction fields and their limits specified (text, bars, tracks, notes, constraints, role)? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 - Is the full content of the payload enumerated, including what is deliberately excluded? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the elements of the scope text listed (bars, positions, tracks, counts, protected material, version)? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are all refusal kinds for results enumerated with their reasons? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "in scope" defined precisely for notes that start before and sound into the range? [Clarity, Spec §Edge Cases]
- [ ] CHK006 - Is the chosen-note rule unambiguous for additions versus modifications/removals? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are bar boundaries defined under metre changes (1-based inclusive bars, half-open ticks)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the result check required to reuse the existing scope and lock rules rather than a second rule set? [Consistency, plan.md]
- [ ] CHK009 - Do the payload minimization rules agree with the section 6 context-minimization requirement? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-001 (0 out-of-scope notes in the payload) be measured against a hand count? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is the patch matrix of SC-002 tied to boundary values (last tick in, first tick out)? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are requirements defined for an instruction written against an older song version? [Coverage, Spec §Clarifications]
- [ ] CHK013 - Are locked items inside the scope required to be listed in the preview? [Coverage, Spec §US1]
- [ ] CHK014 - Are bars beyond the song end addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is behaviour for damaged stored instructions specified? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK016 - Is "never contacts a provider" stated for preview, check and save? [Security, Spec §FR-008]
- [ ] CHK017 - Are privacy limits on stored instructions stated (no credentials, paths, provider data)? [Privacy, Spec §NFR-002]
- [ ] CHK018 - Are keyboard access and spoken names required for the panel? [Accessibility, Spec §FR-009]
- [ ] CHK019 - Is the performance bound tied to a measured test on a named host? [Measurability, Spec §NFR-001]

## Dependencies, Assumptions and Evidence

- [ ] CHK020 - Are the MG-486/487 (consent, payload inspector) and MG-456 boundaries documented? [Dependency, plan.md]
- [ ] CHK021 - Are prior regressions (task scope checks, region locks) named as unaffected? [Regression, Gap]

## Notes

- Agent review pass 2026-12-01: CHK021 gap resolved by adding a regression assumption to the spec. Items left unchecked for the lead.
