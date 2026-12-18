# Matcher Requirements Checklist: Versioned event matcher mg.match/1

**Purpose**: Unit tests for the requirements of MG-3676 (descriptor, version-1 guarantee, ambiguity, hook legacy mode,
comparison, review-tool naming, privacy, determinism, tests)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all three modes, their version and their parameters named in one descriptor definition? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 Is every result that must name its matcher listed (events pair, hook, edit trace, coverage receipts, chart review rows, acceptance sections)? [Completeness, Spec §FR-005..FR-007]
- [x] CHK003 Are the comparison's per-step numbers enumerated, including which need a key map? [Completeness, Spec §Clarifications, research R4]
- [x] CHK004 Is the steps-file format (columns, optional fields, relative paths) defined? [Completeness, Spec §Clarifications, research R4]
- [x] CHK005 Are the hook mode's output fields (status, counts, first five lost lines, survival, label, reason) defined? [Completeness, Spec §FR-004, data-model]

## Requirement Clarity

- [x] CHK006 Is "version 1 = today's behaviour" stated as a no-change guarantee for pairs, kinds, flags and unresolved notes? [Clarity, Spec §FR-002, Assumptions]
- [x] CHK007 Is an ambiguous group defined precisely (grouping by onset within the mode's tolerance, both sides present, more than one note on a side)? [Clarity, Spec §Clarifications]
- [x] CHK008 Is it explicit that ambiguous notes are never paired, never counted as unchanged and counted separately? [Clarity, Spec §FR-003]
- [x] CHK009 Is "old" versus "new" in the comparison named unambiguously (edit-2tick v1 versus identity v1)? [Clarity, Spec §Clarifications]
- [x] CHK010 Is "byte for byte" for the hook reproduction tied to a concrete reference (the frozen surv8 rows, index.tsv sha256)? [Clarity, Spec §SC-003, research R3]

## Requirement Consistency

- [x] CHK011 Do the identity and edit-2tick definitions agree with the chord and single-repitch acceptance scenarios? [Consistency, Spec §US2]
- [x] CHK012 Is the `--tolerance` option consistent with the version-1 guarantee (an override is recorded, never passed off as v1 default)? [Consistency, contracts/match.md, data-model]
- [x] CHK013 Is the edit-trace naming consistent for morph (request index, no event matcher) and write/replace (event matcher)? [Consistency, Spec §FR-006, data-model]
- [x] CHK014 Is the exclusion of hook survival from the comparison justified and consistent with US4? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK015 Are the success criteria countable (100% named, 3+3 group, 97 occurrences and 0 surviving, listed steps only)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK016 Is "numbers unchanged" for existing review tools measurable against the existing tests? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 Are exception flows defined: unknown mode or version, malformed or unreadable steps file, unreadable step files, map mismatch? [Coverage, Spec §Edge Cases, contracts/match.md]
- [x] CHK018 Are edge cases for one-sided tracks, duplicate notes and chained nearby onsets addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is a whole chord moved by one tick still covered by the version-1 rules? [Coverage, Spec §US2 scenario 3]

## Non-Functional Requirements

- [x] CHK020 Are Qt-free, network-free and deterministic-output requirements stated, including group ordering? [Non-functional, Spec §FR-009, data-model]
- [x] CHK021 Is the privacy of the registered steps and hook maps stated (read in place, summaries with counts and hashes only)? [Privacy, Spec §Clarifications, §FR-010, Assumptions]

## Dependencies and Assumptions

- [x] CHK022 Are the predecessor dependencies (MG-3649 trace, the review scripts' mirror as oracle) and the out-of-scope items (no default switch, MG-3677) documented? [Dependency, Spec §Assumptions]
- [x] CHK023 Is the effect on accept.py rule hashes (rule functions untouched; 128-142 may move) recorded? [Assumption, research R5]

## Test Coverage

- [x] CHK024 Does each user story name an independent test on dev fixtures, and are the private runs named as local with recorded summaries? [Coverage, Spec §FR-010, quickstart]
