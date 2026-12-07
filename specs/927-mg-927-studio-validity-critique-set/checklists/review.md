# Review Checklist: studio validity critique-set write|check (MG-927)

**Purpose**: Requirements-quality review (completeness, clarity, consistency, evidence, independence, privacy, exit codes)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Are the inputs of both commands (facts file, template list, output folder, set folder) named? [Completeness, Spec §Clarifications, §FR-001]
- [ ] CHK002 Are all three regenerated files and their exact layouts required to be byte-identical to the committed set? [Completeness, Spec §FR-001, §SC-001]
- [ ] CHK003 Are all problem classes of the check listed (regeneration diff, manifest hashes, statement rules)? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the treatment of the parts of the Python check that are not ported (AST import scan, git freeze order, capture) stated? [Completeness, Spec §FR-005, §Assumptions]
- [ ] CHK005 Are the catalog duties (envelope, exit table, parameter schema, output schema, docs page, client wrapper) required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 Is "byte-identical" tied to named committed files rather than to a vague "same output"? [Clarity, Spec §SC-001]
- [ ] CHK007 Is the independence check defined concretely (transitive include graph, named symbols, list entry fields)? [Clarity, Spec §FR-007, §Clarifications]
- [ ] CHK008 Are the check outcomes (`matches`, `differs`) and their exit code defined without ambiguity? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 Do the Clarifications (exit 0 for a check verdict) and the user stories (US2 scenario 2: exit 0 on differs) agree? [Consistency]
- [ ] CHK010 Do the error codes in the edge cases match the contract's exit-code table? [Consistency, Spec §Edge Cases, contracts/critique-set-cli.md]
- [ ] CHK011 Is the statement "labels only from templates" consistent between FR-002, US3 and the independence check scope? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Are success criteria countable (3 of 3 files, 9 of 9 planted defects, 2 of 2 planted dependencies)? [Measurability, Spec §SC-001..003]
- [ ] CHK013 Is the equivalence evidence named (inputs, classes D/P, where the log lives)? [Traceability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are failure paths defined for unreadable input, invalid JSON, impossible regeneration and an existing output? [Coverage, Spec §Edge Cases, US1]
- [ ] CHK015 Is CRLF input handling specified? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, determinism, custody)

- [ ] CHK016 Is it required that results hold no clock, host or absolute path? [Privacy, Spec §FR-008]
- [ ] CHK017 Are the allowed test inputs restricted (committed set, planted; never registered inputs or the holdout)? [Custody, Spec §FR-009]
- [ ] CHK018 Is determinism required (same inputs, same bytes) via the fixed seed? [Determinism, Spec §FR-001]

## Dependencies & Assumptions

- [ ] CHK019 Is the frozen status of the committed MG-701 files stated as an assumption? [Assumption]
- [ ] CHK020 Is it stated that the Python stays until the removal group and is not edited? [Dependency, Spec §Assumptions]
