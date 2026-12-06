# Build Requirements Quality Checklist: Operator transcript as hash-chained evidence

**Purpose**: Merge-gate review of the MG-737 requirements (build domain: files, tests, registration, boundaries)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all files the feature creates or edits named, with no product source among them? [Completeness, Plan §Project Structure, Spec §FR-012]
- [x] CHK002 - Are the three named tests and the folder that registers them specified, including which build targets they need? [Completeness, Spec §SC-004, Plan §Summary]
- [x] CHK003 - Are all header fields listed with their source (guide file, skill files, version output, presets)? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all child record fields listed, including what counts as an output file? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the deliverable schema file path and its supported subset of JSON Schema stated? [Completeness, Spec §FR-009, Research §R6]
- [x] CHK006 - Is the evidence log for the chain-tamper test named? [Completeness, Gap]
- [x] CHK007 - Are documentation updates (op-cli.md transcript section, outcomes, redaction) required? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK008 - Is the canonical form that is hashed defined exactly (key order, separators, encoding, excluded field)? [Clarity, Spec §FR-002, Data model]
- [x] CHK009 - Are the secret-like patterns enumerated rather than described loosely, and consistent between spec and research? [Clarity, Spec §FR-007, Research §R3]
- [x] CHK010 - Is "the first failing record" defined for each tamper kind (delete, swap, edit, edit with rehash, truncation, append)? [Clarity, Spec §US1, Research §R2]
- [x] CHK011 - Is "free text" defined so that the schema can be checked against it? [Clarity, Spec §FR-008]
- [x] CHK012 - Is the environment digest defined (which variables, what form)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK013 - Are the verify outcomes the same in spec, plan, contract and data model (including any schema outcome)? [Consistency, Spec §FR-006, Contract]
- [x] CHK014 - Is the version 0 behaviour of verify consistent between Edge Cases, FR-006 and the contract? [Consistency]
- [x] CHK015 - Is MG-729 compatibility (replay on a tampered transcript, test expectations) stated without contradicting the chain checks? [Consistency, Spec §FR-011, Research §R7]
- [x] CHK016 - Do the clarifications Q1-Q4 appear in the requirements they govern? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK017 - Are the minimum numbers of tamper cases and secret shapes stated and measurable? [Measurability, Spec §SC-001, §SC-003]
- [x] CHK018 - Is "no secret in the session folder" measurable (which files are scanned)? [Measurability, Spec §SC-003]
- [x] CHK019 - Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Scenarios]

## Scenario and Edge Case Coverage

- [x] CHK020 - Are timeout, empty transcript, header-only transcript and large output folders covered? [Coverage, Spec §Edge Cases]
- [x] CHK021 - Are refused requests on a session that does not exist yet covered (nothing recorded)? [Coverage, Spec §FR-005]
- [x] CHK022 - Is the limit of the chain (a full rewrite with a new head forges it) stated? [Edge Case, Spec §Assumptions]

## Non-Functional, Dependencies and Boundaries

- [x] CHK023 - Are the offline, 0 USD, no-provider, no-resend and no-silent-switch rules stated? [Non-Functional, Spec §FR-012]
- [x] CHK024 - Are the Qt-free core and `python -I` standard-library constraints stated? [Constitution, Plan §Constitution Check]
- [x] CHK025 - Are the predecessor dependencies (MG-729 wrapper, R6-070 studio transcripts) and their touch points documented? [Dependency, Spec §Input]
- [x] CHK026 - Is the absence of r6-* skill files today stated as an assumption with its effect on the header? [Assumption, Spec §Assumptions]

## Notes

- Reviewed at step 4.1 before /speckit-tasks; items failing are fixed in spec/plan, then ticked.
