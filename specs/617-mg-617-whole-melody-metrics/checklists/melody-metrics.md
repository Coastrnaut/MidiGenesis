# Melody Metrics and Override THEME Requirements Checklist: Whole-melody metrics

**Purpose**: Reviewer audit of the requirement quality for MG-617 (whole-song melody line, melody source reporting,
`IN <SECTION> { THEME }`)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean
implementation is complete. Depth: standard; audience: PR reviewer (lead).

## Requirement Completeness

- [ ] CHK001 - Is the set of "melody tracks" defined for each case (lead present, theme tracks only, neither, no pitched notes)? [Completeness, Spec §FR-001..FR-005]
- [ ] CHK002 - Are all metric families that read the shared melody line named as affected? [Completeness, Clarifications]
- [ ] CHK003 - Are all MGL surfaces for the new form listed (parser, formatter, JSON, schema, coverage, docs, preview, retiling)? [Completeness, Spec §FR-007, FR-009]
- [ ] CHK004 - Is the content of the melody source report (kind, tracks, note) specified, including where it appears? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is regeneration of the generated metric and MGL docs a stated requirement? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK006 - Is the 0.02 tolerance tied to named metrics and to a named reference calculation and track selection? [Clarity, Spec §FR-006, SC-001]
- [ ] CHK007 - Is the tie rule at one onset (highest pitch, track order on equal pitch) stated? [Clarity, Edge Cases]
- [ ] CHK008 - Is "theme track" defined by observable note data rather than by plan intent? [Clarity, Clarifications]
- [ ] CHK009 - Is the wording that signals "no Lead-role track" fixed so it can be checked? [Clarity, Spec §FR-004, SC-003]
- [ ] CHK010 - Is the precedence of override THEME against track ENGINE and override ENGINE unambiguous? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK011 - Is the override precedence rule consistent with the existing track-level "ENGINE beats THEME" rule? [Consistency, Research R4]
- [ ] CHK012 - Is "range usage clamped to 1" consistent with the 0.02 match requirement for octave-doubled songs? [Consistency, Edge Cases, FR-006]
- [ ] CHK013 - Is keeping the existing metric ids consistent with "single-lead songs unchanged" (FR-010, US1 scenario 3)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK014 - Is "editing a chorus theme changes them" measurable (which metrics, compared to what)? [Measurability, Spec §SC-002]
- [ ] CHK015 - Are round-trip criteria defined for text format, JSON form and repeat formatting? [Measurability, Spec §SC-004]
- [ ] CHK016 - Is the fixture-preservation criterion explicit about which pinned hashes must stay unchanged and how changes are recorded? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK017 - Are error requirements defined for unknown override themes and duplicate THEME items? [Coverage, Error States]
- [ ] CHK018 - Are override THEME cases in inactive or muted sections addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK019 - Is the Bass-role exclusion for theme tracks justified and stated? [Edge Case, Spec §FR-002]
- [ ] CHK020 - Are phrases (not only themes) covered as override values? [Coverage, Edge Cases]

## Non-Functional, Invariants and Evidence

- [ ] CHK021 - Is retiling of an override theme required to go through the existing lock-checked transactional path (no new mutation path)? [Invariant, Plan §Design]
- [ ] CHK022 - Are the Qt-free/network-free constraints stated for both changed subsystems? [NFR-001]
- [ ] CHK023 - Is determinism of the melody source specified? [NFR-003]
- [ ] CHK024 - Is the evidence for the oracle comparison (lab script run read-only, real compiles, seeds) specified so it cannot be fabricated? [Traceability, Plan §Fixture]
- [ ] CHK025 - Are per-section metrics explicitly excluded with a reason? [Scope, Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead (Round 5 rule).
