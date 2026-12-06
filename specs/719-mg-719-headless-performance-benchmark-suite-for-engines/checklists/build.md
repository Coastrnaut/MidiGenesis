# Build Requirements Quality Checklist: Headless performance benchmark suite

**Purpose**: Merge-gate review of the requirement quality of MG-719 (R6-151), build domain set
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Audience: the autonomous feature agent and the lead at merge. Depth: merge gate.

## Requirement Completeness

- [x] CHK001 - Are all stages named, with what each one times, so a missing stage is detectable? [Completeness, Spec §FR-003]
- [x] CHK002 - Are the grid values of both grids and the default warm-up and iteration counts stated? [Completeness, Spec §FR-002, Ledger scope]
- [x] CHK003 - Are the host and build metadata fields enumerated? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the behaviour defined when a stage fails on a cell (reported, others still run, outcome)? [Completeness, Spec §Edge Cases, §FR-007]

## Requirement Clarity

- [x] CHK005 - Are median, p95 and the bootstrap CI defined precisely (rank rule, resample count, seed, percentiles)? [Clarity, Spec §FR-004, Plan]
- [x] CHK006 - Is "no personal path" defined as a checkable pattern? [Clarity, Spec §SC-004, Plan]
- [x] CHK007 - Is "invocation" defined (one command run) and how invocations are combined? [Clarity, Spec §US2, §FR-006]

## Requirement Consistency

- [x] CHK008 - Do the exit codes in the spec, the contract and the plan agree (0/2/3/5/7)? [Consistency, Spec §FR-007, Contract]
- [x] CHK009 - Do the Technical Context and research name the same Windows calls for host metadata and memory? [Consistency, Plan, Research R3]
- [x] CHK010 - Is "no timing gate" consistent across SC-005, the plan's test design and research R6? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Can each failure the prompt names (missing stage, single-iteration result, missing host metadata) be detected by a named test? [Measurability, Spec §SC-003]

## Constraints

- [x] CHK012 - Are Qt-free, offline, no process launches, unchanged mg_core and the link rule of the CLI library stated? [Constraints, Spec §FR-009, Plan]
- [x] CHK013 - Are the tests' RUN_SERIAL and label requirements stated so the normal suite stays stable? [Constraints, Plan, Research R6]

## Notes

- Review 2026-12-05: CHK001 fixed (FR-003 now says what each stage times); CHK008 fixed (FR-007 now names exit 3 for an
  unreadable merge file, as the contract does); CHK009 fixed (Technical Context names the same calls as research R3).
  All other items met as written.
