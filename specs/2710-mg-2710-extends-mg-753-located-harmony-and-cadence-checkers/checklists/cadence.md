# Cadence Requirements Checklist: MG-2710 versioned route, two-mode audition, closure

**Purpose**: Requirements quality for the versioned route, the two-mode audition and closure wording
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all new options, their defaults and their dependencies on each other and on `cad.type` specified? [Spec §FR-001, Edge Cases]
- [x] CHK002 Are the version fields a version 2 family carries listed, and is byte-identity of default output required? [Spec §FR-002] -- **text changed 12-31, to be read again**
- [x] CHK003 Are every audition row field and its value set specified? [Spec §FR-004, data-model.md] -- **text changed 12-31, to be read again**
- [x] **text changed 12-31, to be read again** CHK004 Is the refusal for performed input without `pre/1` specified, including what the other families do? [Spec §US1 scenario 3]

## Requirement Clarity

- [x] CHK005 Is the mapping from labeller status and reason to ambiguity source exact and ordered? [Spec §Clarifications, US2 scenario 2] -- **text changed 12-31, to be read again**
- [x] **text changed 12-31, to be read again** CHK006 Is "performed" versus "score" input defined from an existing field? [Spec §Clarifications]
- [x] CHK007 Is "closure" defined per subtype with no free wording? [Spec §FR-004, US3] -- **text changed 12-31, to be read again**
- [x] CHK008 Is "audition" defined so that no audio is implied? [Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 Do spec FR-001 and plan design notes agree on which options need version 2? [Spec §FR-001, plan.md] -- **text changed 12-31, to be read again**
- [x] CHK010 Does the closure wording leave the MG-756 seam count and its registry value unchanged? [Spec §FR-006, US3 scenario 1] -- **text changed 12-31, to be read again**
- [x] **text changed 12-31, to be read again** CHK011 Is the chord-map per-phrase-end key and the realised song key stated consistently with MG-753? [Spec §Clarifications, US3 scenario 2]

## Acceptance Criteria Quality

- [x] CHK012 Are the three planted audition cases and their expected sources stated? [Spec §US2 Independent Test, SC-002] -- **text changed 12-31, to be read again**
- [x] CHK013 Is the performed-song success criterion measurable (scope, off-grid count, same subtypes)? [Spec §SC-001] -- **text changed 12-31, to be read again**

## Scope and Rulings

- [x] **text changed 12-31, to be read again** CHK014 Are the parts that need a research or owner ruling (HC seam count, NA-0937 metric routing) named and kept out of the plan? [Spec §FR-006]
- [x] CHK015 Are already-covered ledger ACs (AC-2..AC-5) excluded explicitly? [Spec §Input] -- **text changed 12-31, to be read again**
- [x] CHK016 Is it stated that no frozen checker code path, metric, registry row or CHART input changes? [Spec §FR-006, plan.md Constitution Check] -- **text changed 12-31, to be read again**

## Notes

- Reviewed 2026-12-22; FR-001's option dependencies were made explicit and the plan's design note aligned during review.
