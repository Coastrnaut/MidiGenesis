# Requirements Quality Checklist: Kit records, integrity and fidelity (MG-1044)

**Purpose**: Unit tests for the requirements of MG-1044
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code exists.

## Lineage and status

- [x] CHK001 Are the lineage fields and the meaning of unit, first attempt and retry defined? [Completeness, Spec FR-001]
- [x] CHK002 Is "retry is not a new N" expressed as a measurable rule (units counted, retries linked)? [Measurability, Spec US1, Clarifications]
- [x] CHK003 Is the status set closed, and is the value for an unknown status defined? [Clarity, Spec FR-002]
- [x] CHK004 Is the status set consistent with MG-1043's run statuses? [Consistency, Spec FR-002; MG-1043 data-model note]

## Refusal code

- [x] CHK005 Are presence, emptiness and verbatim-code rules for `refusal_code` stated separately from `reason`? [Clarity, Spec FR-003]
- [x] CHK006 Are all nine study400 tests mapped to acceptance scenarios with expected codes? [Coverage, Spec US8]
- [x] CHK007 Is the MCP rename case given an explicit outcome? [Edge Case, Spec US8-6]

## Integrity and index

- [x] CHK008 Are all integrity finding kinds enumerated and reported by path? [Completeness, Spec FR-004]
- [x] CHK009 Is a missing file required to be explicit, never a pass? [Clarity, Spec US2-3]
- [x] CHK010 Is path escape in `index.csv` handled before any file is opened? [Edge Case, Spec Edge Cases]
- [x] CHK011 Does the FB-015 general index check have its own acceptance scenario? [Coverage, Spec US2-4]

## Privacy

- [x] CHK012 Is the sanitized view defined by an allow-list rather than a deny-list? [Clarity, Clarifications, FR-005]
- [x] CHK013 Is "raw access restricted" given a concrete rule (view outside raw, raw unchanged, raw path not published)? [Completeness, Spec FR-005]
- [x] CHK014 Is redaction defined (what is replaced, length cut)? [Clarity, research R4, Spec FR-005]

## Recovery and atomicity

- [x] CHK015 Are the write order and each kill point's resulting status defined? [Completeness, Spec FR-006, US4]
- [x] CHK016 Is no-overwrite stated with a refusal code? [Clarity, Spec FR-006]
- [x] CHK017 Is a truncated journal line handled? [Edge Case, Spec Edge Cases]

## Curated collection and replay

- [x] CHK018 Are provenance, reason, rights and the two labels required fields with bounds? [Completeness, Spec FR-007, Clarifications]
- [x] CHK019 Are "declared equality" and "clear unavailable" defined with result values? [Clarity, Spec FR-008]
- [x] CHK020 Is the source of recorded responses for replay specified? [Gap fixed, Spec FR-008]
- [x] CHK021 Is "no automatic model call" measurable (spy real sends 0)? [Measurability, Spec SC-006]

## Fidelity checker

- [x] CHK022 Are the fidelity fields and their write time (pre-dispatch or end) listed? [Completeness, Spec FR-009, data-model]
- [x] CHK023 Is every failure code enumerated? [Completeness, Spec FR-011]
- [x] CHK024 Is the scope of S9-6 rules (which routes) defined? [Gap fixed, Spec FR-011a]
- [x] CHK025 Is the failure-rate denominator and the 5% threshold defined with the 1/20 and 2/20 cases? [Measurability, Clarifications, FR-010]
- [x] CHK026 Is "a failure is never an exclusion" stated with a countable rule? [Clarity, Spec FR-014]
- [x] CHK027 Is the behaviour without a wire log defined so absence never passes? [Edge Case, Spec FR-010]
- [x] CHK028 Are rules-file integrity and invalid-rules refusals defined? [Completeness, Spec Edge Cases, contract]
- [x] CHK029 Are expected verdicts required to come from hand tables, not the checker? [Clarity, Spec FR-015]

## Request and seed checks

- [x] CHK030 Are both `request_differs` comparisons (S-nolock vs S, W vs S scope-stripped) and the pairing field defined? [Clarity, Spec FR-013]
- [x] CHK031 Is the seed check tied to the MG-1043 generator? [Dependency, Spec FR-012]

## Dependencies and scope

- [x] CHK032 Are MG-1043, MG-1025, MG-1109 and MG-1078 seams named? [Dependency, Spec Assumptions]
- [x] CHK033 Are P06 placeholder values treated as inputs, not constants? [Assumption, Spec Assumptions]
- [x] CHK034 Is the bench route and registered-run code out of scope? [Scope, Spec Out of Scope, FR-017]

## Notes

- Fixes during review: FR-008 (responses recorded by the seam for replay), FR-011a (S9-6 scope by route).
- `/speckit-implement` reads checklist state but does not change it.
