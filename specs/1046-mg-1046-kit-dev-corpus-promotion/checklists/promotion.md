# Requirements Quality Checklist: Kit dev corpus and promotion (MG-1046)

**Purpose**: Unit tests for the requirements of MG-1046
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code exists.

## Corpus versioning and validation

- [x] CHK001 Are the corpus fields, version rule and hash form defined? [Completeness, Spec FR-001, research R2]
- [x] CHK002 Are the validation refusals (hash, size 1-500, duplicate id, exclusion list) each named? [Completeness, Spec FR-002, Edge Cases]
- [x] CHK003 Is the exclusion list's location and match rule stated? [Clarity, Clarifications]
- [x] CHK004 Is the dev/withheld split of v1 quantified (8/4) and is the default split for runs stated? [Clarity, Clarifications]

## Determinism

- [x] CHK005 Is the determinism criterion measurable (equal sha256, attempt count 24, sends 0)? [Measurability, Spec US1, SC-001]
- [x] CHK006 Is the unknown-version refusal code named? [Clarity, Spec FR-002]

## Regression diagnostics

- [x] CHK007 Are both diagnostics defined from note tuples and the section plan, not the candidate's code? [Clarity, Clarifications, FR-013]
- [x] CHK008 Is comparability (same corpus version and seeds) required with a named refusal? [Completeness, Spec FR-004, Edge Cases]
- [x] CHK009 Is the ban on quality or preference fields in the report explicit? [Clarity, Spec FR-004, SC-002]
- [x] CHK010 Is the planted operation kept out of the shipped catalog? [Completeness, Spec FR-005]

## Promotion record

- [x] CHK011 Is the record schema closed and every field listed, including base and supersedes? [Completeness, Spec FR-006]
- [x] CHK012 Are the evidence levels' required evidence and use-case limits defined? [Clarity, Spec FR-007, data model]
- [x] CHK013 Is the base-version rule defined with a refusal? [Clarity, Clarifications]
- [x] CHK014 Is write-once behaviour (including identical rewrite) defined? [Edge Case, Clarifications, research R6]
- [x] CHK015 Is the F19 boundary (record format here, lifecycle in MG-1069) stated? [Dependency, Spec FR-011, Out of Scope]
- [x] CHK016 Is `retire_candidate`'s caller list rule stated? [Edge Case, Spec Edge Cases]

## Drift and withheld data

- [x] CHK017 Is "corpus change gives a new version" stated with a change record format? [Completeness, Spec FR-008]
- [x] CHK018 Are report denominators defined per corpus version with no combined row, and do the scenario numbers agree with the split? [Consistency, Spec US4, SC-004]
- [x] CHK019 Is tuning on withheld briefs refused with a named code? [Completeness, Spec FR-010]

## Requirement consistency

- [x] CHK020 Are FR ids in order and each referenced by the plan's test table? [Traceability, Spec FR-001..013, plan]
- [x] CHK021 Is "new definition timing and no unrelated build" from KIT-06 placed (cited from MG-1042)? [Coverage, Out of Scope]

## Notes

- Fixes during review: attempt and denominator numbers made consistent with the 8/4 split (US1, US4, SC-004);
  FR-013 moved after FR-012.
