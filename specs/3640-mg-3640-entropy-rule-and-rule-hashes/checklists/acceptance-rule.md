# Acceptance-Rule Requirements Checklist: MG-3640 E1 rule and rule hashes

**Purpose**: Unit tests for the requirements of the E1 rule, grandfathering, stamp and rule hashes
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## E1 definition completeness

- [ ] CHK001 - Is the lead lane identified unambiguously, including which side's resolved track is used? [Clarity, Spec §Definitions]
- [ ] CHK002 - Are chord handling (several notes at one onset) and rests handled by explicit rules? [Completeness, Spec §Definitions]
- [ ] CHK003 - Are the interval units, sign convention and any cap stated? [Clarity, Spec §Definitions]
- [ ] CHK004 - Is the log base stated so that the 0.2 threshold has a fixed unit? [Clarity, Spec §Definitions]
- [ ] CHK005 - Is the minimum input for a defined E1 stated, with the outcome when it is not met? [Edge Case, Spec §Edge cases]
- [ ] CHK006 - Is the comparison boundary (exactly 0.2) and floating-point rounding defined? [Measurability, Spec §Clarifications]
- [ ] CHK007 - Is it stated whether E1 judges only the final pair or also intermediate chain steps? [Scope, Gap]

## Registration and grandfathering

- [ ] CHK008 - Is the precedence order between the built-in list, the list file and the step record explicit? [Clarity, Spec §FR-3]
- [ ] CHK009 - Is the rule start instant a fixed, written value rather than "the commit"? [Measurability, Spec §Definitions]
- [ ] CHK010 - Is the step-record match (hash and id) defined, and is a non-matching record's handling stated? [Completeness, Spec §FR-3]
- [ ] CHK011 - Is the handling of a step record with a missing or unreadable `utc` defined? [Edge Case, Gap]
- [ ] CHK012 - Is the default when no provenance exists stated, with its conservative rationale? [Consistency, Spec §Scenarios 4]
- [ ] CHK013 - Is the list-file format (one id per line, comments, blank lines) and its read failure defined? [Completeness, Spec §FR-3, §Clarifications]

## Stamp

- [ ] CHK014 - Is the stamp text defined for every combination (new, grandfathered, report-only, HD1 dropped)? [Coverage, Spec §FR-4]
- [ ] CHK015 - Is the stamp change consistent with the credit side's "every + part" coverage rule (a superset still credits)? [Consistency, Assumption]

## Rule-hash replay contract

- [ ] CHK016 - Is the set of rules listed in the hash block enumerated, with when each counts as enabled? [Completeness, Spec §FR-5]
- [ ] CHK017 - Is what is hashed per rule (function source text) and per file defined precisely enough to recompute independently? [Measurability, Spec §FR-5, SC-4]
- [ ] CHK018 - Is the order of rules in the block deterministic? [Clarity, Data model]
- [ ] CHK019 - Is the presence of the hash block on error verdicts specified? [Coverage, Spec §Clarifications]
- [ ] CHK020 - Is the hashing path constrained to the project's evidence tool? [Consistency, Spec §FR-5]

## Error handling and non-regression

- [ ] CHK021 - Is it stated that no other check, threshold or verdict path changes? [Consistency, Spec §FR-6]
- [ ] CHK022 - Is the verdict category of an E1 failure (retained reference, not inconclusive) stated? [Clarity, Spec §Scenarios 1]

## Privacy and provenance

- [ ] CHK023 - Is it required that the eight-step measurement stays outside the repository and only paths or hashes are cited? [Completeness, Spec §FR-7]
- [ ] CHK024 - Is it stated that the measurement never changes the eight steps' recorded status? [Consistency, Spec §FR-7, SC-5]

## Test coverage

- [ ] CHK025 - Does each success criterion name an observable outcome a fixture can show (fail, pass, grandfathered by each source, stamp, hashes)? [Measurability, Spec §SC-1..SC-4]
- [ ] CHK026 - Is the test entry point and its prerequisite (a copied bin folder) documented? [Traceability, Quickstart]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
