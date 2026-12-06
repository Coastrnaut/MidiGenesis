# Build Requirements Quality Checklist: Clean-room rebuild check

**Purpose**: Requirement-quality review of MG-795 (R6-080) before tasks; audience: the feature agent and the lead at merge;
depth: merge gate.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including the negative cases of the failure line (differing bundles reported as identical; leaked commits, branches or files)? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Are requirements defined for both modes (compare two bundles; build the candidate in a clean room) and for the development mode without a build? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 - Is the behaviour defined when a clean-room step fails part-way (worktree removal, report, verdict)? [Completeness, Spec §FR-007, §FR-008, Edge Cases]
- [x] CHK004 - Are the report's required fields (outcome, roots, differences, steps, worktree state, main checkout state) specified? [Completeness, Spec §Key Entities, data-model.md]

## Requirement Clarity

- [x] CHK005 - Are "content difference" and "environment difference" defined precisely enough to classify every bundle entry? [Clarity, Spec §Definitions]
- [x] CHK006 - Is "first differing offset" defined unambiguously (which bytes, which origin)? [Clarity, Spec §Definitions, Plan §Assumptions]
- [x] CHK007 - Is "main checkout unchanged" measurable (which git state items are compared)? [Clarity, Spec §FR-007]
- [x] CHK008 - Are "committed presets" and "the Release targets the pipeline calls" defined (where the preset and target list come from)? [Clarity, Spec §FR-002, Plan §Design 4]

## Requirement Consistency

- [x] CHK009 - Do the functional requirements agree with all five clarifications (detached worktree, same machine, Release-only build, binary hashes as environment, offline)? [Consistency, Spec §Clarifications]
- [x] CHK010 - Do the spec, plan and contract use the same verdict words and report file names? [Consistency, contracts/cleanroom.md]
- [x] CHK011 - Is the binary-hash-only scenario consistent with the MG-791 volatile key list (the field is outside the content part)? [Consistency, Spec §US1-2]

## Error and Exit-code Semantics

- [x] CHK012 - Are exit codes limited to the R6-061 classes (0, 2, 3, 5) with every verdict in `outcome` and no new code? [Exit codes, Spec §FR-008]
- [x] CHK013 - Is each usage, io and validation situation mapped to its exit code? [Exit codes, Spec §Edge Cases, contracts/cleanroom.md]

## Traceability

- [x] CHK014 - Does every acceptance scenario map to one of the named tests (governance.r6_cleanroom_compare, governance.r6_cleanroom_planted_diff) or explicitly to E26? [Traceability, Spec §User Scenarios]
- [x] CHK015 - Are the evidence files (test logs under `.autonomy/evidence/MG-795/`, compare-golden.json) named? [Traceability, Plan §Files]

## Constraints

- [x] CHK016 - Are the Qt-free core, offline default, no provider, 0 USD and no out/r6-holdout read stated? [Constraints, Spec §FR-009, Plan §Constitution Check]
- [x] CHK017 - Is it stated that no credential and no home-directory path enters the report or committed fixtures? [Constraints, Spec §FR-009, Plan §Technical Context]
- [x] CHK018 - Is the divergence (pass needs the frozen-build run after MG-769) recorded with the open task named? [Assumption, Spec §Divergence note]

## Notes

- Items are requirement-quality questions; review them against spec.md, plan.md and contracts/ before /speckit-tasks.
