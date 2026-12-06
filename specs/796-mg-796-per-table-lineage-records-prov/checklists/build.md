# Build Requirements Quality Checklist: Per-table lineage records (PROV)

**Purpose**: Requirement-quality review of MG-796 (R6-081) before tasks; audience: the feature agent and the lead at
merge; depth: merge gate.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then scenarios, including the failure line (a table without a complete chain must not pass `check`)? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Is every element of a complete chain listed (entry, fixture, executables with version fields, seeds, command lines)? [Completeness, Spec §Definitions]
- [x] CHK003 - Are the inputs of `write` (bundle and table list) and the source of every hash specified? [Completeness, Spec §FR-002, Plan §Design 2]
- [x] CHK004 - Are requirements defined for inline number markers as well as tables (and figures)? [Completeness, Spec §Clarifications, §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "broken link" defined so that each kind (missing element, hash mismatch, removed relation, undefined endpoint) is distinguishable? [Clarity, Spec §Definitions, contracts/lineage.md]
- [x] CHK006 - Is "the PROV-JSON structure" specified concretely (sections and endpoint rule)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the table list format defined (fields, uniqueness, who writes it)? [Clarity, data-model.md, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Do the requirements agree with the four clarifications (no PROV library, granularity, storage in the bundle content part, offline)? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is the "no volatile field in the content part" rule consistent with recording binary hashes (volatile key name)? [Consistency, Spec §Edge Cases, Plan §Design 3]
- [x] CHK010 - Do spec, plan and contract use the same command names, verdict words and file names? [Consistency, contracts/lineage.md]

## Error and Exit-code Semantics

- [x] CHK011 - Are exit codes limited to the R6-061 classes (0, 2, 3, 5) with verdicts only in `outcome`? [Exit codes, Spec §FR-006]
- [x] CHK012 - Is each io and validation situation of `write`, `query` and `check` mapped to an exit code? [Exit codes, contracts/lineage.md]

## Traceability

- [x] CHK013 - Does every acceptance scenario map to one of governance.r6_lineage_chain, governance.r6_lineage_check, governance.r6_lineage_prov_schema? [Traceability, Spec §User Scenarios]
- [x] CHK014 - Are the evidence files (golden-lineage.json, `.autonomy/evidence/MG-796/`) named? [Traceability, Plan §Files]

## Constraints

- [x] CHK015 - Are offline, 0 USD, no credential, no absolute path, no timestamp and docs/lab/paper/ read-only stated? [Constraints, Spec §FR-007]
- [x] CHK016 - Is the divergence (pass needs the frozen-build run after MG-769) recorded with the open task named? [Assumption, Spec §Divergence note]

## Notes

- Requirement-quality questions; reviewed against spec.md, plan.md and contracts/ before /speckit-tasks.
