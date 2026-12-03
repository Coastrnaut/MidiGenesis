# Review Checklist: Chord-aware melody engines (MG-621)

**Purpose**: Reviewer (lead) audit of requirements quality before and after implementation
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated items are left unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [ ] CHK001 - Is the full list of engines that gain `chord_snap` named, including which of them are the five measured chord-blind engines? [Completeness, Spec §FR-001, Data model]
- [ ] CHK002 - Is the snap's behaviour defined for every field of a note (pitch, onset, duration, velocity, motif id)? [Completeness, Spec §FR-002, Contract]
- [ ] CHK003 - Are the documentation updates for the new parameters (catalogue, MGL reference) specified? [Completeness, Spec §FR-012]
- [ ] CHK004 - Is a regression test required for each of the six changes (snap, span, 3/4 fold, density mode, strong-beat warning, fractional refusal)? [Completeness, Spec §FR-013]
- [ ] CHK005 - Are the entry points that refuse fractional integer values enumerated, and is the intentional exception (internal samplers) stated? [Completeness, Spec §FR-009/FR-010, Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is "strong beat" defined for 4/4, 3/4, 6/x and other meters? [Clarity, Spec §Key Entities]
- [ ] CHK007 - Is the tie rule for equidistant chord tones unambiguous? [Clarity, Spec §FR-002]
- [ ] CHK008 - Is "lengthen kept notes" bounded precisely (next kept onset, end of dropped notes, section end)? [Clarity, Spec §FR-005, Contract]
- [ ] CHK009 - Is the 3/4 fold condition stated precisely enough to show that only failing inputs are affected? [Clarity, Spec §FR-004, Research D3]
- [ ] CHK010 - Is the `span` window (size N + 1, centred, clamped) defined for registers smaller than the window? [Clarity, Spec §FR-011]

## Requirement Consistency

- [ ] CHK011 - Is the strong-beat definition the same for the snap, the warning and the acceptance measurement (fit.py)? [Consistency, Spec §FR-002/FR-006/SC-001]
- [ ] CHK012 - Is `density_mode` as a reserved track parameter consistent with the rule that PARAM names must belong to the engine? [Consistency, Spec §FR-005, Research D4]
- [ ] CHK013 - Do the "defaults unchanged" requirement and the 3/4 bug fix agree on which fixture hashes may change (none)? [Consistency, Spec §FR-003/FR-004, SC-002]

## Acceptance Criteria Quality

- [ ] CHK014 - Are the settings (parameters, register, DENSITY, seeds, songs) used for the 0.85 / 0.7 acceptance specified so it can be reproduced? [Measurability, Spec §SC-001, Clarifications]
- [ ] CHK015 - Is it stated whether the 0.85 / 0.7 thresholds apply per engine mean or per song? [Clarity, Spec §SC-001]
- [ ] CHK016 - Is the contour stepwise criterion (>= 0.5 with span 7) tied to a reproducible context? [Measurability, Spec §SC-005, US5]
- [ ] CHK017 - Are the measures explicitly labelled as symbolic guards rather than quality claims? [Assumption, Spec §Non-goals]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are no-chord, chromatic-chord and no-chord-tone-in-register cases covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Are DENSITY 0, DENSITY >= 1 and polyphonic sustain cases covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Are IN-block parameters covered for refusal and density_mode, not only track parameters? [Coverage, Spec §FR-005/FR-009]
- [ ] CHK021 - Are percussion tracks excluded from the strong-beat warning explicitly? [Coverage, Spec §FR-006]

## Non-Functional Requirements

- [ ] CHK022 - Is determinism (same plan, seed, parameters) required for the new options? [NFR, Spec §NFR-003]
- [ ] CHK023 - Is the Qt-free / network-free boundary and the core-only test coverage required? [NFR, Spec §NFR-001]
- [ ] CHK024 - Is the absence of any provider, network or persisted-data change stated? [NFR, Spec §Data ownership]

## Dependencies and Assumptions

- [ ] CHK025 - Is the predecessor (MG-620) divergence and the shared MGL files with MG-615/MG-619 recorded? [Dependency, Spec §Assumptions]
- [ ] CHK026 - Is the deferred half-cadence pitch choice (research P2 part 1) recorded as a non-goal? [Assumption, Spec §Non-goals]

## Notes

- Reviewer-owned; all items unchecked for the lead.
