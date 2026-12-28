# Kept-Output and Budget Requirements Quality Checklist: MG-4723

**Purpose**: Unit tests for the requirements of MG-4723 (moved here with its part from MG-4708, 2026-12-28; unmerged paid answers kept; worst-case reservation; settle cap)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Outside review 2026-12-25: all items judged against spec, plan and contracts after the lead decisions of 2026-12-25
(uncapped settle with `overreported_tokens`; `fingerprintMax` constructor argument; FR-006 window limits).

## Requirement Completeness

- [ ] CHK001 - Are all three conflict kinds (`overlap`, `context_stale`, `merged_draft`) covered by the keep rule? [Completeness, Spec §Clarifications, §FR-001]
- [ ] CHK002 - Are all product callers that turn candidates off named (full-song windows, both concurrent arms)? [Completeness, Spec §Background, §FR-002]
- [ ] CHK003 - Are both budget layers (shared batch budget, workspace budget reservation) covered by the worst-case rule? [Completeness, Spec §FR-003, §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "worst-case output" defined with its source order (fingerprint maximum, else 128000)? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is it clear which part of usage is capped (output only) and which is charged as reported (input incl. cache)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "before it is shown" tied to a concrete point (before the batch report lists the job)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Is the settle cap consistent with MG-373 FR-007 ("settled with reported usage") and is the deviation stated? [Consistency, Spec §FR-004]
- [ ] CHK008 - Is the keep rule consistent with MG-373's clarification on conflicts and with MG-373 FR-010 determinism? [Consistency, Spec §Background]
- [ ] CHK009 - Is the workspace layer's settle left unchanged deliberately, and is that consistent with the batch settle cap? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Does every FR carry a Given/When/Then and a planted fault naming the red test? [Measurability, Spec §FR-001..FR-005]
- [ ] CHK011 - Are the numbers in the budget scenarios (100000 budget, 1000 limit, 5000 reported) sufficient to tell cap from no cap? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is the store-failure path for a kept conflict specified (batch fails, never a report without the candidate)? [Exception Flow, Spec §Edge Cases]
- [ ] CHK013 - Is the unreported-usage case specified (whole reservation charged)? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the role-share accounting (MG-3523) under the settle cap addressed? [Gap]

## Dependencies and Overlaps

- [ ] CHK015 - Are golden-state changes (reports gaining candidate ids and `overreported_tokens`) named for the part? [Dependency, Spec §Assumptions]
- [ ] CHK016 - Are overlaps with MG-373, MG-363, MG-485, MG-3523 and MG-4314 stated? [Dependency, Gap]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
