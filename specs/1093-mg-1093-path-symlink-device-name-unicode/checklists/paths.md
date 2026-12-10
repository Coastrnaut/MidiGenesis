# Path Requirements Quality Checklist: Path, link, device-name and Unicode tests

**Purpose**: Unit tests for the requirements of MG-1093 (spec, clarifications, plan, contract) before tasks
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are the containment row categories (`..` forms, separators, trailing separators, letter case, prefix-by-characters) all named, with a minimum row count? [Completeness, Spec §FR-001, plan §Design 1]
- [ ] CHK002 - Are all four link rows (outside, inside, chain, dangling) specified with their expected answers? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the allowed-root folder layout (root, parent project, outside targets) stated exactly? [Completeness, Spec §Clarifications, §FR-004]
- [ ] CHK004 - Is the device-name table's content (which names, which variants) enumerated? [Completeness, Spec §US3, §FR-005]
- [ ] CHK005 - Is the Unicode name table (scripts and forms, minimum count) enumerated? [Completeness, Spec §US4, §FR-006, plan §Design 5]
- [ ] CHK006 - Are the fault-map changes (F40-17 covered, AC04 required, junction gap row) specified? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK007 - Is "documented" vs "undocumented" device-name row defined for each rule separately? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the finding line format defined so findings can be counted and forwarded? [Clarity, data-model.md]
- [ ] CHK009 - Is the skip behaviour defined in observable terms (message, exit code, CTest status) rather than "reported"? [Clarity, Spec §FR-003, §Clarifications]
- [ ] CHK010 - Is the expected answer of letter-case rows defined per platform, including canonical spelling effects on existing folders? [Clarity, plan §Design 1, data-model.md]
- [ ] CHK011 - Is "Unicode cut" defined with a byte limit and a validity criterion? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK012 - Do the test names in the contract match FR-008's naming rule and the plan's case list? [Consistency, contracts/path-tests.md, Spec §FR-008]
- [ ] CHK013 - Is the skip exit code consistent between this feature and MG-1092's dispatcher and process case? [Consistency, plan §Design 7]
- [ ] CHK014 - Do SC-003's counts (1 of 4, 1 of 2 without links) match FR-004's planted entries? [Consistency, Spec §SC-003, §FR-004]
- [ ] CHK015 - Are "the case fails only on an over-long result or a crash" (FR-007) and "never silently passed" (US3/US4) consistent? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK016 - Is every success criterion measurable as a count or a percentage? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK017 - Does each user story name the case(s) that verify it? [Traceability, contracts/path-tests.md]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Is the no-privilege path covered for every link-dependent case (links and root)? [Coverage, Spec §FR-003, §FR-004]
- [ ] CHK019 - Are normalizing file systems (NFC/NFD collapse) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Are names invalid on the file system (trailing dot on Windows) kept out of file creation? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Is the refused-root case (missing folder, network path, whole drive) specified with its code? [Coverage, Spec §US2 scenario 2]
- [ ] CHK022 - Are junctions explicitly scoped out with the reason recorded? [Coverage, Spec §Edge Cases, §FR-009]

## Constraints and Dependencies

- [ ] CHK023 - Is the rule "links, device names and odd paths only inside the case's temp folder; cleanup on success" stated? [Constraint, Spec §FR-008]
- [ ] CHK024 - Is "no privilege, registry or machine-wide change" stated? [Constraint, Spec §FR-003]
- [ ] CHK025 - Is "no product change; findings to F08 with the shared-rule request" stated and is the evidence location named? [Constraint, Spec §FR-010]
- [ ] CHK026 - Are the product rules under test and their documented behaviour cited (source of each expectation)? [Dependency, research.md R1]
- [ ] CHK027 - Is the extra library dependency (Qt-free MCP library) justified against the Qt-free core rule? [Dependency, plan §Constitution Check]
