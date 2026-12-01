# Prompt templates Checklist: MG-449 Prompt templates

**Purpose**: Reviewer-owned requirements-quality review (no artist imitation, no hidden content or prompt injection, tested schema, brief integration, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work is
implemented. Generated unchecked (autonomous run, standard depth, audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are all template fields and parameter kinds enumerated with their limits? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 - Is the minimum catalogue size and category coverage stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the exact effects of applying a template on every brief field specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "hidden" defined by an explicit list of character classes? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "instruction override" defined by explicit phrases, and is it stated that this is a content rule rather than a guarantee? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "pure substitution" defined so that an oracle can show no other text is added? [Measurability, Spec §FR-004]
- [x] CHK007 - Is the placeholder syntax and the treatment of literal braces specified? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Is the artist-reference rule the same as the brief's and the lead composer's? [Consistency, Spec §FR-005]
- [x] CHK009 - Are rendered briefs required to pass the same validation as typed briefs (MG-447)? [Consistency, Spec §US3]
- [x] CHK010 - Are genre fields constrained to the existing genre profile identifiers? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 measurable with explicit counts or equality checks? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are refusal requirements defined for typed parameter values (range, choice, braces, hidden characters, artist phrases)? [Coverage, Spec §US2]
- [x] CHK013 - Are requirements defined for applying a template over a non-empty brief? [Edge Case, Spec §Clarifications]
- [x] CHK014 - Is the over-long rendered description case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are duplicate identifiers in the catalogue addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK016 - Is "no outbound request while browsing and applying" stated measurably? [Measurability, Spec §SC-004]
- [x] CHK017 - Are accessible-name and keyboard requirements stated for generated parameter editors? [Accessibility, Spec §FR-007]
- [x] CHK018 - Is template provenance (original text, no copied material) stated? [Provenance, Spec §Dependency]

## Dependencies and Evidence

- [x] CHK019 - Is the distinction from the arrangement form catalogue (MG-251) stated to avoid duplicate authorities? [Consistency, Spec §Dependency]
- [x] CHK020 - Is the exclusion of user-imported and network templates explicit? [Scope, Spec §Non-goals]
- [x] CHK021 - Are evidence expectations (red phase, safety scan over every built-in template) traceable to tasks? [Traceability, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline only; panels undocked pending the MG-466 journey gate placement
