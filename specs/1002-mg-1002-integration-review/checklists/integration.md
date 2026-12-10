# Integration Review Requirements Quality Checklist: MG-1002

**Purpose**: Unit tests for the requirements of the read-only integration review (allowed paths, drift, cherry-pick
authorization) and the runbook draft
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Are all inputs (repository, base, candidate, review file fields) and which are optional specified? [Completeness, Spec §FR-001]
- [x] CHK002 Is the read-only guarantee stated as an exhaustive list of forbidden effects (refs, push, fetch, delete, work tree, objects)? [Completeness, Spec §FR-001]
- [x] CHK003 Is the change set for the allowed-paths comparison defined (from which commit to which)? [Completeness, Spec §FR-002]
- [x] CHK004 Are all blocking and informational finding codes listed with their exit effect? [Completeness, Spec §Key Entities, §FR-007]
- [x] CHK005 Is each operator-conduct case (AC02, AC04, AC06) given a runbook section with rule, adverse case and evidence? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 Is "allowed path" defined (exact file vs folder prefix) and are renames covered? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is "picked" defined so that picks without a recorded source line are still recognised? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK008 Is "restricted commit" bounded (on the restricted ref and not on the base)? [Clarity, Spec §FR-005]
- [x] CHK009 Is the output stream and line order of the review stated in the contract without contradiction? [Clarity, Plan contracts/cli.md]

## Requirement Consistency

- [x] CHK010 Are the drift rules consistent between the user story, FR-003 and the clarification that `base not merged` is always checked? [Consistency]
- [x] CHK011 Are the test names consistent between spec, plan and contract? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK012 Are no-pin, rewritten pin, empty map, unknown trailer commit, restricted merge parent and unresolvable refs covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the case of a candidate with no changes against its base specified? [Gap]
- [x] CHK014 Is the review file's invalid forms (missing, not JSON, wrong schema, empty allowed paths, a pick without a note) specified? [Coverage, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK015 Are the success criteria countable (100% planted findings named, 0 ref changes, exact drift count)? [Measurability, Spec §SC-001..SC-004]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 Are the absence of network, credentials, consent and resend paths stated? [Safety, Spec §FR-010]
- [x] CHK017 Is the portability across the three platforms (no shell) stated? [Non-Functional, Plan]
- [x] CHK018 Is the "kept-branches audit" reuse grounded in something that exists, with the assumption stated? [Assumption, Spec §Assumptions]
