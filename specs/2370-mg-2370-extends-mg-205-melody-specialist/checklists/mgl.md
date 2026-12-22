# Override THEME transforms and score basis Checklist: MG-2370

**Purpose**: Requirements quality for override THEME transforms and the candidate score basis
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the written form of a varied override defined for both MGL text and MGL JSON? [Completeness, Clarifications, Contract]
- [x] CHK002 Is the set of allowed transforms named? [Completeness, Spec §US1 s1]
- [x] CHK003 Is the order of application defined (override transforms, then FOLLOW HARMONY)? [Completeness, Clarifications]
- [x] CHK004 Is the refusal for a failing transform located (path and code)? [Completeness, Spec §US1 s4]
- [x] CHK005 Is the case "transforms without a THEME" (possible in JSON) defined? [Gap, Data model]

## Requirement Clarity

- [x] CHK006 Is "without fork" defined objectively? [Clarity, Spec §Assumptions]
- [x] CHK007 Is the score formula stated with weights and rounding? [Clarity, Spec §US2 s2]
- [x] CHK008 Is the exact label text fixed? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK009 Do the provenance rule (US1 s2) and the clarification on origin text agree? [Consistency]
- [x] CHK010 Does "rationale unchanged" (US2 s4) agree with the clarification on where the label appears? [Consistency]
- [x] CHK011 Is the ENGINE-wins rule consistent with MG-1401's no-effect warning? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 Are SC-001 and SC-002 measurable on planted fixtures? [Measurability, Spec §SC]
- [x] CHK013 Is a ranking assertion defined beyond non-increasing order (planted pair)? [Measurability, Spec §US2 s3]

## Constraints

- [x] CHK014 Are byte-identity for plans without transforms and for stored proposals stated? [Constraint, Spec §FR-002, FR-005]
- [x] CHK015 Are Qt-free core and no-provider constraints stated? [Constraint, Spec §FR-005]
