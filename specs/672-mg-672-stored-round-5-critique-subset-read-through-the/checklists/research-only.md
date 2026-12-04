# Research-only Requirements Quality Checklist: Stored Round 5 critique subset (MG-672, R6-160)

**Purpose**: Unit tests for the requirements of this research-only feature (completeness, clarity, existence,
traceability, no product change), for the feature agent and the lead at merge (depth: merge gate).
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Does every user story carry Given/When/Then acceptance scenarios, including the negative cases of the failure line (missing facts, missing hash, not in census, provider call)? [Completeness, Spec §User Stories 1-3]
- [x] CHK002 - Are the fields each manifest item must carry listed exhaustively (census row, source path, source sha256, item sha256, facts, label, redaction note)? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the selection rule stated for every census source kind, including MG-375 result files named in the prompt? [Completeness, Spec §FR-002, §FR-005]
- [x] CHK004 - Are the not-selected rows required for both stage records and whole sources, each with a reason? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the zero-item and refused/unusable-stage behaviour specified? [Edge Case, Spec §Edge Cases]
- [x] CHK006 - Are the evidence files (logs, command, exit code, sha256, revision) named in the plan? [Completeness, Plan §Evidence]

## Requirement Clarity

- [x] CHK007 - Are "critique" and "census row" defined so that a reviewer can decide membership without reading code? [Clarity, Spec §Context]
- [x] CHK008 - Is "the fact list it was given" defined (source stage, order, id scheme) rather than left to inference? [Clarity, Spec §FR-002, §Assumptions]
- [x] CHK009 - Is item granularity (per finding or change, not per stage) stated and justified? [Clarity, Plan §Assumptions, research R4]
- [x] CHK010 - Is "item sha256" defined precisely enough (canonical serialisation) to be recomputed independently? [Clarity, data-model.md]
- [x] CHK011 - Is the handling of a cited fact id absent from the fact list stated (kept and reported, not a failure)? [Clarity, Spec §Edge Cases, §FR-003]

## Requirement Consistency

- [x] CHK012 - Do the Clarifications (no text copied, request ids hashed, no hand labels, offline) agree with FR-007, FR-010 and FR-011? [Consistency, Spec §Clarifications]
- [x] CHK013 - Do plan Assumptions (fact order, S5a text not a fact) agree with the spec Assumptions and data model? [Consistency]
- [x] CHK014 - Is the stated expected n (6 items from 2 texts) consistent between plan, research and quickstart? [Consistency]

## Existence

- [x] CHK015 - Is every named product-facing artefact either existing or created by this feature: the R6-220 loader and census (existing), the governance test, manifest, README and builder CLI (created)? [Existence, Plan §Project Structure]
- [x] CHK016 - Are the builder CLI commands and exit codes defined in a contract? [Existence, contracts/stored-subset.md]
- [x] CHK017 - Is the CTest registration location and pass marker stated? [Existence, Plan §Project Structure, contracts]

## Traceability

- [x] CHK018 - Is the feature traced to its ledger record (MG-672, R6-160) and its inventory.md rows (C04 R3, C06 R4), stating that it moves no claim reason? [Traceability, Gap]
- [x] CHK019 - Does every acceptance scenario map to a check in the named test `governance.r6_critique_stored_corpus`? [Traceability, Spec §FR-008]
- [x] CHK020 - Is the downstream consumer (E48 / R6-164) and how it reads item text specified? [Traceability, contracts §Library]

## Constraints and boundary

- [x] CHK021 - Is it stated that no product code changes beyond test registration, and that mg_core stays Qt-free? [Constraint, Spec §FR-009]
- [x] CHK022 - Are offline, 0 USD and no-provider-call requirements stated measurably and made detectable? [Constraint, Spec §FR-011, §SC-005, US3 scenario 4]
- [x] CHK023 - Are privacy limits stated (no reply text, prompt text, request id, idempotency key or credential in the manifest; home paths redacted in evidence)? [Constraint, Spec §FR-007, Plan §Evidence]
- [x] CHK024 - Is the single-reader rule (only the R6-220 loader reads recorded evidence) stated as a requirement and kept by the design? [Constraint, Spec §FR-001, Plan §Project Structure]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
