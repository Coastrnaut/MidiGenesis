# Build Requirements Quality Checklist: MGL semantic versioning contract and migration test corpus

**Purpose**: Unit tests for the requirements of MG-727 (build domain) before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are the three named tests and their pass conditions each tied to a functional requirement? [Completeness, Spec §FR-004, §FR-005, §FR-007]
- [x] CHK002 Are the corpus revision labels (1, 2, 3, current, legacy, future) and the minimum corpus size stated? [Completeness, Spec §FR-002, §SC-001]
- [x] CHK003 Is the procedure for re-recording outcomes after an intended change documented as a deliverable? [Completeness, Spec §FR-001, Plan §Design 3]
- [x] CHK004 Are the frozen grammar copies and their per-revision records specified (path, fingerprint, classification)? [Completeness, Data model §GrammarRecord]
- [x] CHK005 Is the registration of the new repository check with its parity record specified, so the batch parity governance test keeps passing? [Completeness, Plan §Technical Context]

## Requirement Clarity

- [x] CHK006 Are the seed and MIDI export version used for recorded fingerprints named explicitly in the spec, not only in the plan? [Clarity, Spec §FR-003]
- [x] CHK007 Is "structural change" versus "editorial change" defined by an explicit field list? [Clarity, Spec §FR-006]
- [x] CHK008 Is the rule for an alternative extended by optional or repeated groups stated precisely enough to classify a case without judgement? [Clarity, Spec §FR-006, Research §R4]
- [x] CHK009 Is it clear which revision counter the governance test checks (grammar revision) versus which one the corpus test checks (schema revision)? [Clarity, Spec §Assumptions, §FR-004, §FR-007]

## Requirement Consistency

- [x] CHK010 Is the prompt's "Python diff tool with python -I" reconciled with the owner's C++ tooling rule and the named .cpp file, with the decision recorded? [Consistency, Plan §Technical Context, Research §R5]
- [x] CHK011 Do the spec's "no change under src/ or include/" and the plan's file list agree (no product file touched)? [Consistency, Spec §FR-008, Plan §Project Structure]
- [x] CHK012 Is "migration note" used consistently between the acceptance scenario wording and the registry behaviour (applied step list plus mgl.migrate.* notes)? [Consistency, Spec §US3, Plan §Known issues]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the outcome defined for a historical document that the current build refuses without a migration (known-breaks table, otherwise failure)? [Coverage, Spec §Edge Cases, §FR-004]
- [x] CHK014 Are planted failure cases enumerated for every named test? [Coverage, Spec §US1-US3, Contract]
- [x] CHK015 Is the behaviour defined when the current schema or grammar revision has no corpus documents or frozen copy? [Edge Case, Spec §US1 AS4, §FR-007]
- [x] CHK016 Is byte-exact storage of corpus files (no line-ending conversion) required? [Edge Case, Spec §FR-002]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 Are the offline, 0 USD and no-provider constraints stated? [Non-functional, Spec §FR-008, Clarifications]
- [x] CHK018 Is the Qt-free requirement for the core test program stated? [Non-functional, Plan §Constitution Check]
- [x] CHK019 Are the source commits of each schema revision recorded and justified? [Assumption, Spec §Assumptions, Research §R2]
- [x] CHK020 Is the evidence location for the test logs named? [Traceability, Spec §SC-004]
- [x] CHK021 Is classification of new SHA-256 literals in the pins manifest addressed? [Dependency, Plan §Constitution Check]

## Notes

- Reviewed per preamble S4.1 before tasks; items are ticked only when the spec or plan meets them.
