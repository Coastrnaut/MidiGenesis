# Crosswalk Requirements Quality Checklist: 42-entry crosswalk (MG-1015)

**Purpose**: Unit tests for the requirements of the entry crosswalk (coverage, approval honesty, historical refs,
negative cases, paid-window and holdout constraints, test honesty)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is the source of the 42 registered ids named exactly, so "registered" has one meaning? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all row fields listed with their allowed values or source? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK003 - Is the proposed disposition of every one of the 42 ids stated, with totals that add to 42? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the successor defined for every disposition class, including retire rows? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the historical commit defined, and is its choice justified against the registration files? [Completeness, Spec §FR-006, research.md R4]
- [x] CHK006 - Are the E41 split (row here, relations in F13) and its closing condition written down? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK007 - Is "approval" defined with allowed states and what an approved row must carry (reviewer, date format)? [Clarity, Spec §FR-004]
- [x] CHK008 - Are the retirement refusal reasons named exactly, with one reason per refusal and a defined order? [Clarity, Spec §FR-009, data-model.md]
- [x] CHK009 - Is "call provenance" defined as a concrete value derived from repository data? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is "mutation caught" for AC03 defined as a specific mutant and a specific failing case? [Clarity, Spec §FR-012]
- [x] CHK011 - Is "not verified" for commit reachability defined, including when it applies? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK012 - Do the disposition totals in FR-003, SC-001/SC-003 and the quickstart expected output agree? [Consistency]
- [x] CHK013 - Is the input-class wording (dev-inputs / holdout-input) consistent across Edge Cases, FR-002, Assumptions and the data model? [Consistency]
- [x] CHK014 - Are the fields that must equal the registration files the same in FR-007, Clarifications and the data model? [Consistency]
- [x] CHK015 - Does the refusal-reason list match between FR-009, User Story 2 and the data model? [Consistency]

## Acceptance Criteria Quality

- [x] CHK016 - Is each AC id (R8F31-AC01, AC03) mapped to named tests? [Traceability, Spec §User Stories]
- [x] CHK017 - Are the success criteria countable (42/42, at least 9 planted defects, 5 reasons + 1 allowed, 4 cases)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK018 - Do the tests' pass rules avoid trivially passing (exit code plus named output, FAIL lines)? [Measurability, contracts/crosswalk-check.md]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are negative cases specified for missing, unknown and duplicate rows, empty fields, bad values and hash drift? [Coverage, Spec §User Story 1]
- [x] CHK020 - Is the shallow-clone / no-Git case specified for both the check and the query? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Are line-ending differences (LF vs CRLF checkout) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Are characters that break the file format (tab, semicolon, brackets) excluded by a requirement? [Edge Case, Spec §FR-015]
- [x] CHK023 - Is the allowed retirement case specified so the query is shown to say yes, not only no? [Coverage, Spec §User Story 2]

## Non-Functional, Constraints and Honesty

- [x] CHK024 - Does the spec forbid the agent from setting any approval, so no approval is invented? [Honesty, Spec §FR-004]
- [x] CHK025 - Are the paid-window and holdout prohibitions (no out/, no holdout, no provider, no registered run) stated as requirements? [Constraint, Spec §FR-013]
- [x] CHK026 - Is "data only, no entry code change" stated with the exact protected paths? [Constraint, Spec §FR-013]
- [x] CHK027 - Are the AC03 inputs required to be hand-written synthetic lists with hand-written expected outcomes (independent of the product)? [Independence, Spec §FR-011]
- [x] CHK028 - Is the tooling constraint (C++/CMake, Qt-free, offline) stated? [Constraint, Spec §FR-014]
- [x] CHK029 - Is it stated that run status uses repository facts only and does not claim RC1 outcomes? [Honesty, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK030 - Are the downstream readers of the crosswalk (MG-1016, MG-1050, MG-1082, MG-1085) and the research approval dependency named? [Dependency, Spec §User Story 1]
- [x] CHK031 - Is the gap "no entry step list calls call-log today" disclosed with where the wiring goes? [Assumption, research.md R5]

## Notes

- Items are evaluated against spec.md, plan.md, research.md, data-model.md and contracts/ before /speckit-analyze.
- Review 2026-12-09 (feature agent, before /speckit-analyze): 31/31 met after spec fixes: User Story 3 gains the
  argv-only scenario (CHK017/CHK027 vs FR-011); E41 wording names MG-1085 for code retirement (CHK006); research-
  decides rows refuse with "disposition is not retire" (CHK015); shallow/no-Git refusal reason named (CHK020);
  FR-007 adds call provenance and forbidden characters (CHK014, CHK022); FR-009 states the reason order (CHK008);
  FR-008 defines when history is unavailable (CHK011); FR-006 justification reworded to the freeze fact (CHK005).
