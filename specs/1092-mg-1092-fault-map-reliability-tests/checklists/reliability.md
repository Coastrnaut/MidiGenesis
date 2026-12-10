# Reliability Requirements Quality Checklist: Fault map and reliability tests

**Purpose**: Unit tests for the requirements of MG-1092 (spec, clarifications, plan, contract) before tasks
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all eight fault-map columns defined with an allowed-value rule for each? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 - Are the existing Round 3 and MG-1025 tests that the map must name listed by test name somewhere in the design? [Completeness, Spec §FR-002, research.md R1]
- [ ] CHK003 - Is the set of acceptance ids that must have a covered row stated exactly (and how MG-1093 extends it)? [Completeness, Spec §FR-003, data-model.md]
- [ ] CHK004 - Are evidence outputs (count lines, seed, hashes) named for every case so a reviewer knows what each log shows? [Completeness, data-model.md "Case result line"]
- [ ] CHK005 - Is the behaviour defined when the named lock cannot be created (skipped, never pass)? [Completeness, Spec §Edge Cases, plan §12]

## Requirement Clarity

- [ ] CHK006 - Is "registered" defined unambiguously (which list, which build tree)? [Clarity, Spec §Clarifications, §FR-003]
- [ ] CHK007 - Are the kill delays, round counts and minimum file-reaching rounds quantified? [Clarity, Spec §FR-004, §SC-002]
- [ ] CHK008 - Is "not older than the last reported revision" defined against the child's ACK lines? [Clarity, Spec §FR-004, data-model.md]
- [ ] CHK009 - Is "success record" defined as a concrete artifact and when it is written? [Clarity, Spec §Clarifications, §FR-006]
- [ ] CHK010 - Is the per-input time bound quantified and is its measurement point stated? [Clarity, Spec §FR-007]
- [ ] CHK011 - Is the expected typed code per failing writer step stated (create/write/flush/backup/replace)? [Clarity, Spec §US4 scenario 1]

## Requirement Consistency

- [ ] CHK012 - Do the case names in the contract match the case list in the plan and the family naming rule in FR-009? [Consistency, contracts/reliability-tests.md, plan §Design 2, Spec §FR-009]
- [ ] CHK013 - Do SC-002..SC-006 counts match the numbers in the FRs and clarifications (20 rounds, 200 races, 5 steps + 2 real, 1,000 inputs, 10 s, 20 runs)? [Consistency, Spec §SC]
- [ ] CHK014 - Is the treatment of `ws.store.busy` in races consistent between the edge cases and the plan? [Consistency, Spec §Edge Cases, plan §5]
- [ ] CHK015 - Are the "no product change" statement and FR-011 (record a defect as a finding, mark the row gap) consistent? [Consistency, Spec §Input, §FR-011]

## Acceptance Criteria Quality

- [ ] CHK016 - Is every user story's independent test tied to at least one named CTest case? [Traceability, contracts/reliability-tests.md]
- [ ] CHK017 - Can SC-001 (planted maps refused) be measured by count and by row naming? [Measurability, Spec §SC-001]
- [ ] CHK018 - Is each acceptance id (AC01, AC02, AC03, MAL, PROC) mapped to requirement and success-criterion ids? [Traceability, contract table]

## Scenario and Edge Case Coverage

- [ ] CHK019 - Are the kill-before-first-save and kill-after-replace-before-report cases defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Is a person's edit racing a non-person writer covered, including what "not lost" means? [Coverage, Spec §US3 scenario 2]
- [ ] CHK021 - Are oversized declared lengths required to be refused without allocating the declared size? [Edge Case, Spec §FR-007]
- [ ] CHK022 - Is a malformed input that parses as valid allowed and counted, rather than failing the case? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements and Constraints

- [ ] CHK023 - Is the file-location constraint (own TEMP folder under the build tree, cleanup on success, kept on failure) stated? [Constraint, Spec §FR-009, §Edge Cases]
- [ ] CHK024 - Is "kill only processes the test started" stated, and is the kill mechanism limited to the test's own children? [Constraint, Spec §FR-010, research.md R3]
- [ ] CHK025 - Are no-Qt, no-network, no-provider, no-registry and no machine-wide setting rules stated? [Constraint, Spec §FR-010]
- [ ] CHK026 - Is the honesty limit stated (process kill only, no power cut claimed; rows ship pending review)? [Assumption, Spec §Assumptions]
- [ ] CHK027 - Are test names required to be ASCII? [Constraint, Spec §FR-009]

## Dependencies and Assumptions

- [ ] CHK028 - Is the assumption that SQLite workspace crashes are covered by MG-558..562 recorded with those test names? [Assumption, Spec §Assumptions, research.md R1]
- [ ] CHK029 - Are predecessor dependencies (MG-1025 writer, MG-1034 family helper) named with what is used from each? [Dependency, Spec §Input, plan §Technical Context]
