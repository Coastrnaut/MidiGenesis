# Build Requirements Quality Checklist: Plan replay and reproduce for MGL songs

**Purpose**: Merge-gate review of how the MG-670 requirements are written
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/replay.md](../contracts/replay.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 Does every behaviour (file replay, stored plan replay, MCP replay) have Given/When/Then scenarios, negative cases included? [Completeness, Spec §US1-US3]
- [x] CHK002 Is the failure line of the input (a stored offline plan fails to reproduce on its build) detectable by a named scenario? [Completeness, Spec §US1 sc.1, US2 sc.1]
- [x] CHK003 Are the report fields (hashes, tracks, build, outcome, mismatches) specified? [Completeness, Data model]
- [x] CHK004 Are the error cases (plan file, recorded file, expected hash, no plan, malformed revision) specified with codes? [Coverage, Contract]

## Requirement Clarity

- [x] CHK005 Is "recorded output" defined precisely (the SMF of `mgl compile --out`, export version 3, or its sha256)? [Clarity, Spec §FR-001, Plan §Assumptions]
- [x] CHK006 Is "per track" defined (SMF MTrk chunks, index and name) and are mismatch kinds defined? [Clarity, Data model]
- [x] CHK007 Is `build_match` defined (which provenance fields, unknown handling)? [Clarity, Research §R3]
- [x] CHK008 Is the seed source of a stored plan stated (stored compile seed, `--seed` overrides)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 Do the clarification answers agree with FR-003, FR-005 and FR-010? [Consistency, Spec §Clarifications]
- [x] CHK010 Do plan Assumptions (locked-base replay, MG-286 local evidence) agree with the spec? [Consistency, Plan §Assumptions]
- [x] CHK011 Does the contract error table agree with the spec's edge cases? [Consistency, Contract]

## Error, Exit-Code and Verdict Semantics

- [x] CHK012 Is the verdict reported in `result.outcome` with exit 0, with the outcome values listed for the catalog? [Spec §FR-003, FR-009]
- [x] CHK013 Does every error use an existing exit code (no new one)? [Spec §FR-009]
- [x] CHK014 Is it stated that the legacy `midigenesis reproduce` stays unchanged? [Spec §FR-008]

## Traceability

- [x] CHK015 Does every acceptance scenario map to a named test (`cli.r6_studio_reproduce_mgl`, `mcp.r6_plan_replay`)? [Traceability, Plan §Test mapping]
- [x] CHK016 Is the evidence location and content named? [Traceability, Plan §Test mapping]
- [x] CHK017 Are the fixtures (R6-004 songs, seed) named? [Traceability, Spec §SC-001]

## Constraints

- [x] CHK018 Is the Qt-free, I/O-free core API constraint stated? [Constraint, Spec §FR-006]
- [x] CHK019 Is offline-only and file-names-only output stated? [Constraint, Spec §FR-010]
- [x] CHK020 Is the MCP tool stated read-only with no path argument? [Constraint, Spec §US3, Research §R4]

## Notes

- Items are evaluated in the checklist review (preamble S4.1) before /speckit-tasks.
