# Review Checklist: Chord-aware melody engines (MG-621)

**Purpose**: Reviewer (lead) audit of requirements quality before and after implementation
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated items are left unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [x] CHK001 - Is the full list of engines that gain `chord_snap` named, including which of them are the five measured chord-blind engines? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 - Is the snap's behaviour defined for every field of a note (pitch, onset, duration, velocity, motif id)? [Completeness, Spec §FR-002, Contract]
- [x] CHK003 - Are the documentation updates for the new parameters (catalogue, MGL reference) specified? [Completeness, Spec §FR-012]
- [x] CHK004 - Is a regression test required for each of the six changes (snap, span, 3/4 fold, density mode, strong-beat warning, fractional refusal)? [Completeness, Spec §FR-013]
- [x] CHK005 - Are the entry points that refuse fractional integer values enumerated, and is the intentional exception (internal samplers) stated? [Completeness, Spec §FR-009/FR-010, Clarifications]

## Requirement Clarity

- [x] CHK006 - Is "strong beat" defined for 4/4, 3/4, 6/x and other meters? [Clarity, Spec §Key Entities]
- [x] CHK007 - Is the tie rule for equidistant chord tones unambiguous? [Clarity, Spec §FR-002]
- [x] CHK008 - Is "lengthen kept notes" bounded precisely (next kept onset, end of dropped notes, section end)? [Clarity, Spec §FR-005, Contract]
- [x] CHK009 - Is the 3/4 fold condition stated precisely enough to show that only failing inputs are affected? [Clarity, Spec §FR-004, Research D3]
- [x] CHK010 - Is the `span` window (size N + 1, centred, clamped) defined for registers smaller than the window? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK011 - Is the strong-beat definition the same for the snap, the warning and the acceptance measurement (fit.py)? [Consistency, Spec §FR-002/FR-006/SC-001]
- [x] CHK012 - Is `density_mode` as a reserved track parameter consistent with the rule that PARAM names must belong to the engine? [Consistency, Spec §FR-005, Research D4]
- [x] CHK013 - Do the "defaults unchanged" requirement and the 3/4 bug fix agree on which fixture hashes may change (none)? [Consistency, Spec §FR-003/FR-004, SC-002]

## Acceptance Criteria Quality

- [x] CHK014 - Are the settings (parameters, register, DENSITY, seeds, songs) used for the 0.85 / 0.7 acceptance specified so it can be reproduced? [Measurability, Spec §SC-001, Clarifications]
- [x] CHK015 - Is it stated whether the 0.85 / 0.7 thresholds apply per engine mean or per song? [Clarity, Spec §SC-001]
- [x] CHK016 - Is the contour stepwise criterion (>= 0.5 with span 7) tied to a reproducible context? [Measurability, Spec §SC-005, US5]
- [x] CHK017 - Are the measures explicitly labelled as symbolic guards rather than quality claims? [Assumption, Spec §Non-goals]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are no-chord, chromatic-chord and no-chord-tone-in-register cases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Are DENSITY 0, DENSITY >= 1 and polyphonic sustain cases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are IN-block parameters covered for refusal and density_mode, not only track parameters? [Coverage, Spec §FR-005/FR-009]
- [x] CHK021 - Are percussion tracks excluded from the strong-beat warning explicitly? [Coverage, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK022 - Is determinism (same plan, seed, parameters) required for the new options? [NFR, Spec §NFR-003]
- [x] CHK023 - Is the Qt-free / network-free boundary and the core-only test coverage required? [NFR, Spec §NFR-001]
- [x] CHK024 - Is the absence of any provider, network or persisted-data change stated? [NFR, Spec §Data ownership]

## Dependencies and Assumptions

- [x] CHK025 - Is the predecessor (MG-620) divergence and the shared MGL files with MG-615/MG-619 recorded? [Dependency, Spec §Assumptions]
- [x] CHK026 - Is the deferred half-cadence pitch choice (research P2 part 1) recorded as a non-goal? [Assumption, Spec §Non-goals]


## Amendment 2026-12-03: sentence redesign under chord_snap (US6, FR-014..FR-018, SC-006)

- [x] CHK027 - Is the scope in which the basic idea is reused (one engine call, i.e. one track section) stated unambiguously, including direct callers without a shared theme? [Clarity, Spec §FR-014, §Clarifications 2026-12-03]
- [x] CHK028 - Is the fragment length (first half of the basic idea) and the handling of a cadential body longer than half a unit specified? [Completeness, Spec §FR-015]
- [x] CHK029 - Are the candidate shifts (exact range, scale requirement, scale-step range, register) and the full tie-break order specified so that the choice is deterministic? [Clarity, Spec §FR-016]
- [x] CHK030 - Is "the same pitches as the fragment before it" defined for fragments of different lengths, and is the fallback when no shift remains specified? [Edge Case, Spec §FR-017, §Edge Cases]
- [x] CHK031 - Are all six SC-006 thresholds stated with their aggregation (mean of 12 runs, per-song mean of seeds, every run) and measurement method? [Measurability, Spec §SC-006]
- [x] CHK032 - Is "consecutive bar copy" defined precisely enough (pitches, onsets within the bar, durations) to be measured the same way by engineering and research? [Clarity, Spec §Clarifications 2026-12-03]
- [x] CHK033 - Is the conflict between FR-002 (timing unchanged under snap) and the redesign (later sentences reuse the first rhythm) resolved explicitly? [Conflict, Spec §FR-002, §FR-014]
- [x] CHK034 - Is the owner's direction quoted and the research proposal cited as the source of the acceptance numbers? [Traceability, Spec §Amendment, §US6]
- [x] CHK035 - Are the structures that take the redesign (sentence, compound period) and those that keep the D8 behaviour listed? [Completeness, Spec §FR-018, §Clarifications]
- [x] CHK036 - Is snap-off byte identity (and unchanged values for the other four engines) stated as a requirement rather than an assumption? [Consistency, Spec §FR-018, §SC-006, §FR-003]
- [x] CHK037 - Is cross-section reuse recorded as a non-goal with its follow-up condition (own opt-in parameter)? [Scope, Spec §Non-goals]
- [x] CHK038 - Are unit_bars values other than 2 and 4 (1 and 3) covered by edge-case requirements even though they have no numeric acceptance? [Coverage, Spec §Edge Cases]
- [x] CHK039 - Is it stated that the measures are symbolic guards and no listening claim is made for the redesign? [Assumption, Spec §Non-goals]

## Authored-lead snap (amendment 2026-12-03, second)

- [x] CHK040 - Is the owner's decision quoted verbatim with the question it answers, and is the research reason for not flipping the default recorded? [Traceability, Spec §Amendment, §US7]
- [x] CHK041 - Is "lead track" defined unambiguously (which ROLE values, tracks without ROLE)? [Clarity, Spec §FR-019, §Clarifications]
- [x] CHK042 - Is "chord-aware engine" defined by an objective test rather than a hand-kept list? [Clarity, Spec §FR-019]
- [x] CHK043 - Are all authoring paths that must apply the rule enumerated, and are excluded paths (prompt templates, arrangement templates, MCP, CLI compile, specialist engine swaps) named with reasons? [Completeness, Spec §FR-021, §FR-023, §Assumptions]
- [x] CHK044 - Is the rule for explicit values (0 and 1, track and IN-block level) stated consistently across FR-022, the edge cases and the clarifications? [Consistency, Spec §FR-022]
- [x] CHK045 - Are IN-block engine switches (mixed chord-aware and other engines) covered, including the documented limit for sections without an IN block? [Edge Case, Spec §Edge Cases]
- [x] CHK046 - Is the byte-identity guarantee for hand-written plans and non-AI composition requests measurable (text, notes, fingerprints)? [Measurability, Spec §FR-023, §SC-007]
- [x] CHK047 - Is it specified whether the stored model proposal or only the generation plan carries the added parameter? [Clarity, Spec §Clarifications]
- [x] CHK048 - Is idempotence (applying the rule twice) required and testable? [Acceptance Criteria, Spec §FR-020]
- [x] CHK049 - Is the interaction with later specialist engine swaps on a lead that carries the parameter recorded as a known limit or follow-up? [Gap, Spec §Assumptions]
- [x] CHK050 - Is the decision not to change the songwriter guide / model reference (and to keep the MG-628 prompt hashes) recorded with its rationale? [Assumption, Spec §Assumptions]

## Notes

- Reviewer-owned; all items unchecked for the lead.
- Agent review 2026-12-03 (US7, CHK040..CHK050): all items checked against spec/plan/contracts. CHK041: the
  clarification now states MGL knows no `melody` role (the test matches the plan kit's). CHK044: the clarification on
  explicit values was aligned with FR-022 and convergence T053 (an explicit IN-block value no longer suppresses the
  track value for the other sections).
