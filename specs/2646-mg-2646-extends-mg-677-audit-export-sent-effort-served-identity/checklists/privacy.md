# Privacy and Correctness Checklist: MG-2646 audit export identity

**Purpose**: Requirements-quality review of the per-call effort and served identity and the summary counts
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement written well enough; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the per-call keys and their value types (string or null, bool) specified? [Completeness, Spec §FR-001, §FR-002, Data model]
- [ ] CHK002 Are the summary keys and the `none` bucket specified? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the one golden change named with its old sha256, and is the new one required to be named? [Completeness, Spec §SC-003]
- [ ] CHK004 Are the expectations of the passed MG-677 test that change named? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK005 Is "requested" defined for the case where the record holds no separate requested id? [Clarity, Research §R1]
- [ ] CHK006 Is the meaning of a null effort stated, including audits older than the effort field? [Clarity, Spec §Edge Cases, Research §R2]

## Requirement Consistency

- [ ] CHK007 Is the configuration grouping stated as unchanged, consistent with the existing summary-count expectations? [Consistency, Spec §FR-004, Research §R3]
- [ ] CHK008 Do the contract examples agree with the acceptance scenarios? [Consistency, Contract, Spec §US1, §US2]

## Privacy

- [ ] CHK009 Is redaction of every copied string required? [Privacy, Spec §FR-005]
- [ ] CHK010 Are prompts, answers, keys, private paths and request/response hashes excluded, with planted values as the proof? [Privacy, Spec §Edge Cases, §SC-002]

## Scenario Coverage and Scope

- [ ] CHK011 Is the answer-without-model case covered? [Edge Case, Spec §Clarifications]
- [ ] CHK012 Are planted faults (dropped effort, wrong match flag) named as failures the test must catch? [Coverage, Spec §SC-004]
- [ ] CHK013 Is per-task aggregation placed out of scope as a split, with the reason? [Scope, Spec §Assumptions]
- [ ] CHK014 Is determinism of the export stated? [Non-Functional, Spec §FR-006]
