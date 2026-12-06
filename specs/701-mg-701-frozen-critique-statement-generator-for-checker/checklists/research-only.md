# Research-only Requirements Quality Checklist: Frozen critique statement generator

**Purpose**: Unit tests for the requirements of MG-701 (R6-211) at merge-gate depth
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)
**Audience**: autonomous feature agent and the lead at merge

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all six construction classes defined with the label each one fixes? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the split of the 200 contradicted or unsupported statements over the four classes specified? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the fields every statement record carries listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the source of the measured facts (command, songs, capture record) specified? [Completeness, Spec §FR-004]
- [x] CHK005 - Are the files covered by the sha256 manifest named? [Completeness, Spec §FR-006, Plan §Project Structure]
- [x] CHK006 - Is the loading rule that checker features must follow documented? [Completeness, Spec §FR-008, contracts/validation-set.md]
- [x] CHK007 - Are the README contents (classes, counts, loading rule, limits) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK008 - Is "stated precision" defined so that agreement and disagreement can be decided mechanically? [Clarity, Plan §Precision rule]
- [x] CHK009 - Is "checker paths" defined as a concrete, frozen path list? [Clarity, Spec §FR-007, Plan §Import and freeze rules]
- [x] CHK010 - Are the five surface-form families named and is "several forms per class" quantified? [Clarity, Spec §FR-005]
- [x] CHK011 - Is "invented metric" defined against the registry ids and documented aliases? [Clarity, Spec §Edge Cases]
- [x] CHK012 - Is "located fact" defined (where the locator comes from and its bar span)? [Clarity, Plan §Facts]
- [x] CHK013 - Is "frozen before the checker" defined as a checkable ordering rule? [Clarity, Spec §US2, Plan §Import and freeze rules]

## Requirement Consistency

- [x] CHK014 - Do the label counts in FR-001, the class counts in FR-002 and SC-001 agree? [Consistency]
- [x] CHK015 - Do the Clarifications (python -I, offline, 0 USD) agree with FR-009 and the plan's Constitution Check? [Consistency]
- [x] CHK016 - Is the file list in the plan consistent with the files named in the R6-211 prompt (validity.py, critique_templates.json, tests/r6/critique/validation_set/)? [Consistency]

## Acceptance Criteria Quality and Traceability

- [x] CHK017 - Does every acceptance scenario map to the one named test governance.r6_critique_validation_set? [Traceability, Spec §FR-010]
- [x] CHK018 - Is each detectable failure of the prompt (label disagrees, regeneration differs, set changes after checker code) covered by a scenario with a planted defect? [Coverage, Spec §US1-2]
- [x] CHK019 - Are the paper reasons (C04-R3, C06-R4, inventory.md) and the ledger record (MG-701, R6-211) cited, with "moves no claim reason" stated? [Traceability, Spec §Input]
- [x] CHK020 - Is the evidence named (test log under .autonomy/evidence/MG-701/)? [Traceability, Gap]

## Existence

- [x] CHK021 - Does every named command (`studio analyze --all`, `validity.py critique ...`), file and CTest either exist or get created by this feature? [Existence]
- [x] CHK022 - Are the predecessor outputs this feature depends on (R6-004 songs and sidecars, R6-069 `studio analyze --all`) named? [Dependency, Spec §Input]

## Edge Case Coverage

- [x] CHK023 - Are unknown (null) metric values, missing located facts and duplicate texts addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK024 - Is the behaviour defined when git history is unavailable for the freeze-order rule? [Edge Case, Plan §Import and freeze rules]

## Boundaries

- [x] CHK025 - Is the product boundary stated (no src/ change; only a CTest registration)? [Constraint, Spec §Assumptions]
- [x] CHK026 - Is it stated that no provider is contacted and no listening or participant step exists? [Constraint, Spec §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
