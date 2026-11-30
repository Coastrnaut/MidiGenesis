# Counterpoint Specialist Requirements Quality Checklist: MG-210

**Purpose**: Reviewer-owned unit tests for the MG-210 requirements (configurable style constraints, no unintended crossings, controlled dissonance, voice independence, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all review finding kinds (crossing, parallel perfect, strong and weak dissonance, dissonance share, spacing, similar run, texture) enumerated with their codes? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 - Is the default set of reviewed voice pairs (single-line track pairs, two-voice tracks) fully specified, including drum exclusion? [Completeness, Clarifications]
- [x] CHK003 - Are both style presets defined with a value for every constraint? [Completeness, Clarifications]
- [x] CHK004 - Are the error codes for every refusal path (no voices, bad request, locked, infeasible) specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Are "simultaneity", "dissonance", "strong beat" and "prepared suspension" defined precisely enough to recompute by hand? [Clarity, Clarifications]
- [x] CHK006 - Is the voice-separation rule for two-voice tracks deterministic, including simultaneous onsets and empty voices? [Clarity, Clarifications]
- [x] CHK007 - Is "unintended crossing" distinguished from a crossing allowed by the style, with a stated severity for each? [Clarity, Spec §FR-002]
- [x] CHK008 - Is the ranking formula, including the case of a zero ceiling, unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the candidate filter (zero violations) consistent with the review rules, so a kept candidate can never produce a review warning under the same style? [Consistency, Spec §FR-001, §FR-004]
- [x] CHK010 - Are the preset limits consistent with the catalog generator's own constants where the research claims they match? [Consistency, research.md Decision 1]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 (zero crossings and parallels) be verified by an oracle independent of the specialist's code? [Measurability, Spec §SC-001]
- [x] CHK012 - Is the "impossible style" of SC-002 concretely defined so the infeasible path is reproducible? [Measurability, Spec §SC-002]
- [x] CHK013 - Does SC-003 name every hand-built problem kind and the expected bar? [Measurability, Spec §SC-003, quickstart]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are pairs that never sound together, imitative late entries and tracks with three or more simultaneous notes covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the effect of locked notes inside a regenerated section on the two-voice condition addressed? [Edge Case, Gap]
- [x] CHK016 - Are invalid style overrides (ceiling outside 0..1, negative or excessive limits) specified as refusals? [Exception Flow, Clarifications]

## Non-Functional, Locks, Offline and Provenance

- [x] CHK017 - Are locked tracks, sections and notes covered by explicit refusal and survival requirements, including approval? [Coverage, Spec §FR-005, §US3]
- [x] CHK018 - Is the offline deterministic default stated, with provider commentary optional, bounded, minimized and mock-labelled? [Coverage, Spec §FR-007]
- [x] CHK019 - Is it stated that no network, credentials or spending are involved in the default path? [Non-Functional, Constitution II]
- [x] CHK020 - Are the attempt bound and candidate limit quantified? [Non-Functional, Spec §FR-004]
- [x] CHK021 - Are register sources cited for the rules, and is the within-track crossing limitation documented? [Provenance, research.md]
- [x] CHK022 - Is it explicit that no exercise, melody or artist style is copied and generators are used only through the registry? [License, Spec §Assumptions]

## Evidence and Regression

- [x] CHK023 - Are red-phase and native feature-check evidence paths specified? [Traceability, plan.md]
- [x] CHK024 - Is preservation of existing Debug, Release and core-only suites a stated acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked findings linked to bars and tracks, private dry runs plus the MG-202 lock invariant, refused locked tracks and sections, the narrowed MG-212 jitter rule and its plan-revision limitation (documented), and the fixed one-bar transition window; offline deterministic default with labelled mock provenance.
