# Requirements Review Checklist: Orchestration equivalence section (MG-960)

**Purpose**: Requirements-quality review of the orchestration section (rows O1-O9, rule 5.3, inputs 5.1 and no-peek,
research conditions 5 and 10, the OK-line rule, registration byte-identity and the check's planted cases)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation
is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Are all nine rows O1-O9 required, each with its delivering features named? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Is the planted-case list of every row required to match equivalence-checklist.md section 5.2, with a minimum count per row? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 Is the rule 5.3 table required with file, field path, declaring feature, declaring commit and hash effect? [Completeness, Spec §FR-004]
- [x] CHK004 Are volatile journal fields required separately from code-identity fields? [Completeness, Spec §FR-005]
- [x] CHK005 Are proposed path-map rows required for every moved orchestration function, with conflicts listed as open items? [Completeness, Spec §FR-006]
- [x] CHK006 Is research condition 10 stated in full: emitter-derived required/optional classes with src file:line, old defaults kept exactly for optional keys, exit 5 naming key and file for a missing required key, fix-and-rerun in a run of record, every old silent default listed? [Completeness, Spec §FR-007]
- [x] CHK007 Is research condition 5 (old raise maps to a matching technical_failure or refusal record) required per command? [Completeness, Spec §FR-008]
- [x] CHK008 Is research's list of checks at merge required in the section? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK009 Are the allowed verdict values and their meanings defined, including when `pending` is allowed? [Clarity, Spec §FR-011, §FR-014]
- [x] CHK010 Are the allowed input classes (5.1) enumerated rather than described loosely? [Clarity, Spec §FR-009, Clarifications]
- [x] CHK011 Is "declared before the group merged" made checkable (commit fields plus a named research step)? [Clarity, Spec §FR-014, Clarifications]
- [x] CHK012 Is the O5 and O9 planted-count basis ("one per rule", "one per exit code") defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK013 Do the delivering-feature lists in FR-002 agree with round7-plan.md section 3 (g)? [Consistency, Spec §FR-002]
- [x] CHK014 Is the split of the check between MG-960 (orchestration rules) and MG-962 (per-entry rules) stated consistently? [Consistency, Clarifications, Plan Summary]
- [x] CHK015 Do the planted copies of the check avoid naming the holdout path in committed files, consistent with `governance.r7_tests_no_holdout_names` (MG-966)? [Conflict, Spec §FR-012, Contract]

## Acceptance Criteria Quality

- [x] CHK016 Is the OK-line rule stated: OK printed only on a clean pass, FAIL lines, PASS and FAIL regular expressions, planted failing cases? [Acceptance, Spec §FR-012]
- [x] CHK017 Are the success criteria countable (9 rows, 5 planted copies, 0 holdout references)? [Measurability, Spec §SC-001..SC-006]

## Scenario and Edge Case Coverage

- [x] CHK018 Are unmerged or unspecced delivering features (OB) covered with a defined verdict? [Coverage, Spec Edge Cases]
- [x] CHK019 Is the case of a difference in an undeclared field covered (row `different`, group returned, no late declaration)? [Edge Case, Spec US2, Edge Cases]
- [x] CHK020 Is the case of matching rejection but different record (for example line number in O4) covered? [Edge Case, Spec Edge Cases]

## Non-Functional, Safety and Registration

- [x] CHK021 Is the no-peek rule stated: no holdout, backup or sealed briefs named, no estimate on S inputs written? [Safety, Spec §FR-009, §SC-006]
- [x] CHK022 Is the registration rule stated: frozen.json, its pinned files and the deviation-log registration rows byte-unchanged? [Registration, Spec §FR-010]
- [x] CHK023 Is the check required to run without a build, Python, git or network and never walk out/? [Constraint, Spec §FR-013]

## Dependencies and Assumptions

- [x] CHK024 Are the predecessor features and the "implement waits until they are reported done" rule documented? [Dependency, Spec Assumptions]
- [x] CHK025 Is research ownership of the path map stated (engineering proposes only)? [Assumption, Spec Assumptions, §FR-006]

## Notes

- Review 2026-12-07: 25/25 met after one fix. CHK015 was a conflict (a committed planted copy and the script would
  have named the holdout path, tripping MG-966's name check); FR-012 and the contract now build the text at run time.
- Reviewer evaluates each item against spec.md, plan.md and contracts/ before `/speckit-analyze`.
