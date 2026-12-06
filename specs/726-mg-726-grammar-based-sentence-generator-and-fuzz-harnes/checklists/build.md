# Build Requirements Quality Checklist: Grammar-based sentence generator and fuzz harness

**Purpose**: Merge-gate review of the requirement quality of MG-726 (R6-167), build domain set
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Audience: the autonomous feature agent and the lead at merge. Depth: merge gate. Out of scope per preamble P2.

## Requirement Completeness

- [x] CHK001 - Are all 10 mutation classes listed with an expected code (or prefix) and span rule? [Completeness, Spec §FR-004, Contract]
- [x] CHK002 - Are the stages every case runs through enumerated (lex, parse, semantic, lint, format, compile) with their bounds? [Completeness, Spec §FR-005]
- [x] CHK003 - Are the finding kinds defined, including the three this feature adds (expectation, stability, disagreement)? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [x] CHK004 - Is "alternative" defined precisely enough to count (which branches, how identified)? [Clarity, Spec §FR-002, Plan]
- [x] CHK005 - Is "valid by construction" defined (grammatical; semantic and lint diagnostics allowed)? [Clarity, Spec §Edge Cases, §Assumptions]
- [x] CHK006 - Are "plausible terminals" given concrete pools or rules rather than left open? [Clarity, Spec §FR-003, Plan]
- [x] CHK007 - Is "rare production" for the plant defined so the planted test is reproducible? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK008 - Do the determinism requirement (byte-identical reports) and the timing requirement (per-case time) agree, with timings kept apart? [Consistency, Spec §FR-008, §US2]
- [x] CHK009 - Do the Clarifications (2 s soft budget, 10 s hard cap, 20,000 notes) agree with FR-005 and the Edge Cases? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Can coverage 100% at k >= 50 be measured from the report alone? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "the planted bug is found" defined as a specific finding (kind, stage, alternative)? [Measurability, Spec §SC-002]

## Traceability

- [x] CHK012 - Does each user story map to one named test and the evidence location? [Traceability, Spec §Assumptions]

## Constraints

- [x] CHK013 - Are Qt-free, offline, single-threaded, deterministic and report privacy (hashes, codes, counts; no paths) stated? [Constraints, Spec §FR-009]

## Edge Case Coverage

- [x] CHK014 - Are recursion limits, oversized compiles, slow cases and an unreachable production addressed? [Edge Case, Spec §Edge Cases, §US1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
