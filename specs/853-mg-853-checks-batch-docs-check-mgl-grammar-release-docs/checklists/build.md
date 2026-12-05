# Build Requirements Quality Checklist: MG-853 (R6-277) checks batch: docs check, MGL grammar, release docs, online-offer docs

**Purpose**: Unit tests for the requirements of this batch (merge gate depth)
**Created**: 2026-12-05
**Audience**: autonomous feature agent and the lead at merge
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/cli.md](../contracts/cli.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including the negative (planted defect) cases? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Are all eight CTest names of the batch (seven named tests plus docs.check_negative) listed with the subcommand that replaces each? [Completeness, Spec §Context]
- [ ] CHK003 - Is every planted defect class of the folded docs harness named in a scenario (DRIFT, EXIT, FOREIGN, COUNT, COUNT-KIND, GENERATED, MODEL, LINK, ANCHOR, SAMPLE, missing tool)? [Completeness, Spec §US2-1]
- [ ] CHK004 - Are the release-docs self-test cases (19 defects, the allowed claim, the missing input) all covered by a scenario? [Completeness, Spec §US2-3]
- [ ] CHK005 - Is the requirement that documented commands keep being executed with the built tools stated explicitly? [Completeness, Spec §FR-003]
- [ ] CHK006 - Are the documents that name the deleted scripts listed with the required update? [Completeness, Spec §US3-4]

## Requirement Clarity

- [ ] CHK007 - Are the success criteria measurable (test counts, 100% parity cases, 0 differing bytes, 0 differing names, 0 remaining files)? [Clarity, Spec §SC-001..SC-004]
- [ ] CHK008 - Is "verdict" defined (exit code, defect lines/count/digest) so that "a verdict differs" is decidable? [Clarity, Spec §Key Entities, Plan §Parity]
- [ ] CHK009 - Is "job" defined with its fields and result files so the driver/program split is unambiguous? [Clarity, Data model]
- [ ] CHK010 - Are the pass lines each test matches stated so "same pass expression" can be checked? [Clarity, Contracts §cli.md]

## Requirement Consistency

- [ ] CHK011 - Do the Clarifications (offline, 0 USD) agree with FR-008 and the plan's Constitution Check? [Consistency, Spec §Clarifications, §FR-008]
- [ ] CHK012 - Are the test counts consistent between SC-001, the Context table and the plan's count check (7 named tests, docs.check_negative extra)? [Consistency, Spec §SC-001, Plan §Known issues]
- [ ] CHK013 - Are timeouts in the plan consistent with "same timeouts" in FR-004? [Consistency, Spec §FR-004, Plan §Registrations]

## Error and Exit-code Semantics

- [ ] CHK014 - Are exit codes 0/1/2 defined for every subcommand, and is the protocol-only exit 3 stated never to reach CTest? [Exit codes, Contracts §cli.md, Plan §Assumptions]
- [ ] CHK015 - Are missing-input, missing-tool, timeout and unsplittable-command outcomes specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the behaviour of a program-running check invoked without the driver specified? [Edge Case, Plan §Job protocol]
- [ ] CHK017 - Is it stated that no new diagnostic classes or exit codes reach users (defect classes unchanged)? [Consistency, Spec §FR-002]

## Traceability

- [ ] CHK018 - Does every acceptance scenario map to a named CTest and an evidence file? [Traceability, Spec §Traceability]
- [ ] CHK019 - Are the evidence files named (parity.md, parity JSON, ctest-names before/after/diff)? [Traceability, Spec §US3-2]

## Constraints

- [ ] CHK020 - Are the Qt-free, offline, no-download and no Windows-only API constraints stated for the new code and its CMake? [Constraints, Spec §FR-008]
- [ ] CHK021 - Is the no-home-path / no-credentials rule for evidence files stated? [Privacy, Spec §FR-008]
- [ ] CHK022 - Is the boundary "no src/ change; checks, registrations, documents only" stated? [Scope, Plan §Summary, §Project Structure]
- [ ] CHK023 - Is the rule "delete in the same commit that switches the registration" stated? [Constraints, Spec §FR-007]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
