# Acceptance-Rule Requirements Checklist: MG-3640 E1 rule and rule hashes

**Purpose**: Unit tests for the requirements of the E1 rule, grandfathering, stamp and rule hashes
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## E1 definition completeness

- [x] CHK001 - Is the lead lane identified unambiguously, including which side's resolved track is used? [Clarity, Spec §Definitions]
- [x] CHK002 - Are chord handling (several notes at one onset) and rests handled by explicit rules? [Completeness, Spec §Definitions]
- [x] CHK003 - Are the interval units, sign convention and any cap stated? [Clarity, Spec §Definitions]
- [x] CHK004 - Is the log base stated so that the 0.2 threshold has a fixed unit? [Clarity, Spec §Definitions]
- [x] CHK005 - Is the minimum input for a defined E1 stated, with the outcome when it is not met? [Edge Case, Spec §Edge cases]
- [x] CHK006 - Is the comparison boundary (exactly 0.2) and floating-point rounding defined? [Measurability, Spec §Clarifications]
- [x] CHK007 - Is it stated whether E1 judges only the final pair or also intermediate chain steps? [Scope, Gap]

## Registration and grandfathering

- [x] CHK008 - Is the precedence order between the built-in list, the list file and the step record explicit? [Clarity, Spec §FR-3]
- [x] CHK009 - Is the rule start instant a fixed, written value rather than "the commit"? [Measurability, Spec §Definitions]
- [x] CHK010 - Is the step-record match (hash and id) defined, and is a non-matching record's handling stated? [Completeness, Spec §FR-3]
- [x] CHK011 - Is the handling of a step record with a missing or unreadable `utc` defined? [Edge Case, Gap]
- [x] CHK012 - Is the default when no provenance exists stated, with its conservative rationale? [Consistency, Spec §Scenarios 4]
- [x] CHK013 - Is the list-file format (one id per line, comments, blank lines) and its read failure defined? [Completeness, Spec §FR-3, §Clarifications]

## Stamp

- [x] CHK014 - Is the stamp text defined for every combination (new, grandfathered, report-only, HD1 dropped)? [Coverage, Spec §FR-4]
- [x] CHK015 - Is the stamp change consistent with the credit side's "every + part" coverage rule (a superset still credits)? [Consistency, Assumption]

## Rule-hash replay contract

- [x] CHK016 - Is the set of rules listed in the hash block enumerated, with when each counts as enabled? [Completeness, Spec §FR-5]
- [x] CHK017 - Is what is hashed per rule (function source text) and per file defined precisely enough to recompute independently? [Measurability, Spec §FR-5, SC-4]
- [x] CHK018 - Is the order of rules in the block deterministic? [Clarity, Data model]
- [x] CHK019 - Is the presence of the hash block on error verdicts specified? [Coverage, Spec §Clarifications]
- [x] CHK020 - Is the hashing path constrained to the project's evidence tool? [Consistency, Spec §FR-5]

## Error handling and non-regression

- [x] CHK021 - Is it stated that no other check, threshold or verdict path changes? [Consistency, Spec §FR-6]
- [x] CHK022 - Is the verdict category of an E1 failure (retained reference, not inconclusive) stated? [Clarity, Spec §Scenarios 1]

## Privacy and provenance

- [x] CHK023 - Is it required that the eight-step measurement stays outside the repository and only paths or hashes are cited? [Completeness, Spec §FR-7]
- [x] CHK024 - Is it stated that the measurement never changes the eight steps' recorded status? [Consistency, Spec §FR-7, SC-5]

## Test coverage

- [x] CHK025 - Does each success criterion name an observable outcome a fixture can show (fail, pass, grandfathered by each source, stamp, hashes)? [Measurability, Spec §SC-1..SC-4]
- [x] CHK026 - Is the test entry point and its prerequisite (a copied bin folder) documented? [Traceability, Quickstart]

## Hook survival and label (decisions 161 and 163)

- [x] CHK027 - Is the hook-map input (file, format owner, read-only use) and its match to O defined? [Completeness, Spec §FR-8]
- [x] CHK028 - Is survival defined as a number in 0..1 with the exact counting method and tolerance? [Clarity, Spec §FR-8]
- [x] CHK029 - Are the label's trigger (survival exactly 0) and its never-blocking status stated? [Clarity, Spec §FR-9]
- [x] CHK030 - Are the null cases (another O, unmapped, no occurrence) and an unreadable map handled? [Edge Case, Spec §FR-8]
- [x] CHK031 - Does a success criterion show survival 1, 0 with the label, null, and an unchanged verdict? [Measurability, Spec §SC-6]

## Decisions 168 and 171

- [x] CHK032 - Is "moving interval" defined and is the source of the count (scorer first, documented fallback) stated? [Clarity, Spec §FR-10]
- [x] CHK033 - Is it explicit that e1_short_lead never exempts and never changes the verdict? [Consistency, Spec §FR-10]
- [x] CHK034 - Does the spec list each add/remove refusal found and what was done with it? [Completeness, Spec §FR-11]
- [x] CHK035 - Are the kept guards enumerated so the relaxation cannot be read as removing any of them? [Consistency, Spec §FR-11]
- [x] CHK036 - Is the line alignment rule for unequal line counts defined in the parent's numbering? [Clarity, Spec §FR-11b]
- [x] CHK037 - Is notes-per-bar defined (bar count source and default meter)? [Clarity, Spec §FR-12]
- [x] CHK038 - Do success criteria cover added, removed, short-lead and the unchanged 8? [Measurability, Spec §SC-5, SC-7, SC-8]

- [x] CHK039 - Is lane 27's exemption justified with its source and is the unchanged CHART v1 scoring stated? [Clarity, Spec §FR-13]

## Notes

- Evaluated 2026-12-17 against spec/plan/data-model/contracts/quickstart. Fixed before ticking: CHK001 (lead side),
  CHK007 (FR-1a), CHK011 (FR-3c utc), CHK015 (assumption), CHK016/CHK017 (FR-5 rule list and hash input), CHK023
  (FR-7 citation rule), CHK026 (quickstart MG_BIN_DIR).
- `/speckit-implement` reads checklist state but does not change markers.
