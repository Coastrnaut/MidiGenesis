# Requirements Quality Checklist: Plan directive realization (MG-637)

**Purpose**: Reviewer audit of the MG-637 requirements (directive realization, no-effect warnings, regressions, locks, offline, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the
implementation is complete. Generated items start unchecked.

## Requirement Completeness

- [x] CHK001 - Is a realized-or-warned outcome specified for each of the five directives (ENERGY TO, VARIATION, DEVELOPMENT, VOICING, CADENCE)? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 - Are all no-effect situations of the realized directives enumerated (same-energy ramp, VARIATION 0, theme/muted cells, DEVELOPMENT NONE/unplaced/single statement)? [Completeness, Spec §Edge Cases, §FR-005]
- [x] CHK003 - Are all four surfaces that must show the warning named (validate, compile, lint, studio editor)? [Completeness, Spec §FR-006, §US2]
- [x] CHK004 - Is the fate of the existing `mgl.compile.unrealized` notes for these directives specified, including which other notes stay? [Completeness, Spec §FR-007]
- [x] CHK005 - Are coverage-matrix status changes listed per construct id? [Completeness, Spec §FR-008]
- [x] CHK006 - Is the model-reference re-pin requirement stated with the hash-change record? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 - Is the energy ramp quantified (gain formula, reference point, velocity bounds)? [Clarity, Spec §FR-001, §Assumptions]
- [x] CHK008 - Is the VARIATION amount mapped to a countable number of changed notes and a bounded pitch move? [Clarity, Spec §FR-002]
- [x] CHK009 - Is "developed form" defined per DEVELOPMENT value, including which statements change? [Clarity, Spec §FR-003]
- [x] CHK010 - Are the warning code, severity and path format fixed? [Clarity, Spec §Clarifications, §FR-005]

## Requirement Consistency

- [x] CHK011 - Is the CADENCE warning consistent with the unchanged cadence validation (both may appear)? [Consistency, Spec §FR-004]
- [x] CHK012 - Do the IN-override and track VARIATION precedence rules agree with existing arrangement semantics? [Consistency, Spec §FR-002]
- [x] CHK013 - Is the order of DEVELOPMENT and FOLLOW HARMONY stated so MG-620 behaviour is preserved? [Consistency, Spec §FR-003]
- [x] CHK014 - Are the AI prompt texts that still advise against these directives explicitly declared out of scope rather than contradicted? [Consistency, Spec §Non-goals]

## Acceptance Criteria Quality

- [x] CHK015 - Can each of SC-001..SC-004 be checked objectively (counts, hashes, surfaces)? [Measurability, Spec §SC]
- [x] CHK016 - Is the byte-identical requirement scoped precisely to plans not using the realized directives? [Measurability, Spec §FR-010, §US3]
- [x] CHK017 - Is it required that every intentionally changed hash be listed with old/new values and a reason? [Evidence, Spec §US3]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are runtime shortfalls (VARIATION rounding to zero, no candidate pitch) defined as non-errors? [Edge Case, Spec §Clarifications]
- [x] CHK019 - Are invalid plans (validation errors) defined to produce no directive warnings? [Exception Flow, Spec §Edge Cases]
- [x] CHK020 - Are pitch and velocity range limits defined for developed/varied notes? [Edge Case, Spec §Edge Cases, §FR-001]

## Non-Functional, Locks, Durability, Privacy, Access

- [x] CHK021 - Are lock and stale-revision invariants stated for realized output? [Coverage, Spec §FR-011]
- [x] CHK022 - Is "no unintended network" stated (core only, no provider calls)? [Coverage, Spec §NFR-001]
- [x] CHK023 - Is it stated that nothing new is persisted and no format/schema migration occurs? [Durability, Spec §NFR-002, §Clarifications]
- [x] CHK024 - Is human control preserved (warnings never refuse a plan; author decides)? [Human control, Spec §Clarifications]
- [x] CHK025 - Are keyboard access and caret activation of the warning specified for the editor? [Accessibility, Spec §FR-012]
- [x] CHK026 - Is the privacy bound of warning text stated? [Privacy, Spec §FR-012]
- [x] CHK027 - Is determinism per seed required for every realization? [Coverage, Spec §FR-010, §SC-004]

## Dependencies and Assumptions

- [x] CHK028 - Is the unmerged predecessor MG-636 recorded as a divergence? [Dependency, Spec header]
- [x] CHK029 - Are the default constants (energy gain, variation share, drum spread) recorded as reversible assumptions? [Assumption, Spec §Assumptions]
- [x] CHK030 - Is the mapping of "plan editor" to the studio MGL editor justified? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Lead review 2026-12-03: all items ticked after closing gaps in spec.md (FR-002 drum clamp, FR-003 statement numbering and theme-only scope, FR-004 both cadence diagnostics, FR-005 path format and human control, FR-009 composed prompt pins, DEVELOPMENT edge case, evidence file names, MG-636 merge update).
