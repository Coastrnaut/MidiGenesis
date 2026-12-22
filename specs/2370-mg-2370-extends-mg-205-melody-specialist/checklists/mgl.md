# Override THEME transforms and score basis Checklist: MG-2370

**Purpose**: Requirements quality for override THEME transforms and the candidate score basis
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the written form of a varied override defined for both MGL text and MGL JSON? [Completeness, Clarifications, Contract]
- [ ] CHK002 Is the set of allowed transforms named? [Completeness, Spec §US1 s1]
- [ ] CHK003 Is the order of application defined (override transforms, then FOLLOW HARMONY)? [Completeness, Clarifications]
- [ ] CHK004 Is the refusal for a failing transform located (path and code)? [Completeness, Spec §US1 s4]
- [ ] CHK005 Is the case "transforms without a THEME" (possible in JSON) defined? [Gap, Data model]

## Requirement Clarity

- [ ] CHK006 Is "without fork" defined objectively? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is the score formula stated with weights and rounding? [Clarity, Spec §US2 s2]
- [ ] CHK008 Is the exact label text fixed? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 Do the provenance rule (US1 s2) and the clarification on origin text agree? [Consistency]
- [ ] CHK010 Does "rationale unchanged" (US2 s4) agree with the clarification on where the label appears? [Consistency]
- [ ] CHK011 Is the ENGINE-wins rule consistent with MG-1401's no-effect warning? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Are SC-001 and SC-002 measurable on planted fixtures? [Measurability, Spec §SC]
- [ ] CHK013 Is a ranking assertion defined beyond non-increasing order (planted pair)? [Measurability, Spec §US2 s3]

## Constraints

- [ ] CHK014 Are byte-identity for plans without transforms and for stored proposals stated? [Constraint, Spec §FR-002, FR-005]
- [ ] CHK015 Are Qt-free core and no-provider constraints stated? [Constraint, Spec §FR-005]
