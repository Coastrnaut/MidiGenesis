# Research Quality Checklist: RP-167 Process friction

**Purpose**: Unit tests for the requirements of the process-friction study (measurement validity, reproducibility, referencing, classification, scope, privacy/offline)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all five requested quantities (attempts, second gates by cause, start-to-pass time, reopens, conflicting files) each covered by a functional requirement? [Completeness, Spec §FR-002..FR-006]
- [x] CHK002 Are the rework commit classes to count enumerated explicitly? [Completeness, Spec §FR-007]
- [x] CHK003 Are the required fields of a process proposal enumerated? [Completeness, Spec §FR-009]
- [x] CHK004 Is the output location of machine-readable data specified? [Completeness, Spec §FR-011, Plan]

## Requirement Clarity

- [x] CHK005 Is "rework event" defined precisely enough to count? [Clarity, Spec §Key Entities]
- [x] CHK006 Is the start and end timestamp source for start-to-pass defined, including fallbacks? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "reopened" defined as an observable ledger transition? [Clarity, Spec §FR-005]
- [x] CHK008 Is "fix after merge" defined with a matching rule? [Clarity, Spec §Clarifications]
- [x] CHK009 Is the engineering versus research commit filter defined by an explicit rule? [Clarity, Spec §Clarifications]
- [x] CHK010 Is the ranking rule for the top 5 time sinks stated? [Clarity, Spec §FR-008]

## Classification Rules

- [x] CHK011 Is the cause taxonomy closed (including "other") so each feature gets exactly one primary cause? [Consistency, Spec §FR-003]
- [x] CHK012 Is a precedence order defined for features where several causes match? [Clarity, Spec §Clarifications]
- [x] CHK013 Are the keyword rules that map evidence to causes documented? [Traceability, Research §R3]
- [x] CHK014 Is the treatment of batch-wide re-records (many features re-gated together) specified? [Edge Case, Spec §Edge Cases]

## Measurement Validity

- [x] CHK015 Is the method for recovering merge conflicts (not stored in history) specified, with its limitation? [Measurement, Spec §Edge Cases, Research §R2]
- [x] CHK016 Are counts that can only be lower bounds (usage-limit interruptions) required to be labelled as such? [Validity, Spec §Assumptions]
- [x] CHK017 Is the exclusion of pre-history (Round 1-2) attempts from duration and cause analysis stated? [Validity, Spec §Edge Cases]
- [x] CHK018 Is the analysed period defined by an observable boundary? [Clarity, Spec §Assumptions]

## Acceptance Criteria Quality and Reproducibility

- [x] CHK019 Is reproducibility defined as identical counts from a pinned revision? [Measurability, Spec §SC-003]
- [x] CHK020 Is "every count carries a reference" objectively checkable, with a defined reference form (hash of 7+ hex or MG ID)? [Measurability, Spec §SC-001, US1]
- [x] CHK021 Is the cause-total consistency rule stated? [Measurability, Spec §SC-002]
- [x] CHK022 Do proposals require acceptance criteria checkable by a command or ledger query? [Measurability, Spec §US2]

## Scope, Privacy and Offline

- [x] CHK023 Are the allowed outputs and forbidden areas (product code, tests, CMake, scripts/, ledger, feature.json, MG IDs) listed? [Scope, Spec §FR-012]
- [x] CHK024 Is the no-network, no-provider rule stated? [Privacy, Spec §FR-001]
- [x] CHK025 Is it stated that no credential or key files are read? [Privacy, Gap]
- [x] CHK026 Is the boundary with RP-166 (gate wall time) stated to avoid duplicate claims? [Scope, Research §R5]

## Notes

- Evaluated 2026-12-03: 24 of 26 met as written; CHK025 fixed by adding the credential-file rule to FR-001; CHK026 fixed by adding the RP-166 boundary to Assumptions. 26/26 ticked.
