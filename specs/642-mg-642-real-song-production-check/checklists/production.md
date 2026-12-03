# Production Check Requirements Quality Checklist: MG-642 Real song production check

**Purpose**: Unit tests for the requirements of the real song production check (cost safety, no resend, durability,
privacy, evidence, regressions) before the lead's real run.
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.
Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is the hard cap value and its owner approval date stated together with the clamping rule? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the run allowance defined in terms of the requested budget, the hard cap and the committed ledger total? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are all stages of the stage table listed with their lane and whether they are required or optional? [Completeness, Spec §FR-002, §FR-009]
- [x] CHK004 - Are the evidence files the run must write enumerated? [Completeness, Spec §FR-008]
- [x] CHK005 - Is what the lead commits after the real run (and what stays out) specified? [Completeness, Spec §Clarifications]
- [x] CHK006 - Is the album bible inclusion rule specified with both the stop line and the hard cap? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK007 - Is "stop at 80%" quantified against a named base (allowance, not the hard cap) with an example figure? [Clarity, Spec §US1, §FR-004]
- [x] CHK008 - Is "worst case" defined precisely enough that the preflight bound can be shown to dominate every actual request? [Clarity, Spec §FR-005]
- [x] CHK009 - Is "uncertain request" defined consistently with the campaign definition of MG-633? [Clarity, Spec §FR-006]
- [x] CHK010 - Is "finished offline" defined (which plan, which stages, how announced)? [Clarity, Spec §FR-004, §Edge Cases]

## Requirement Consistency

- [x] CHK011 - Do the preflight refusal rule and the run-time stop rule use the same stop line? [Consistency, Spec §FR-004, §FR-005]
- [x] CHK012 - Are exit codes consistent between dry run, refusal, held and budget-stop outcomes? [Consistency, Contract]
- [x] CHK013 - Is the "no silent fallback" rule consistent with the offline finish after a stop or hold? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-002 (same number of provider calls after resume) be measured from recorded counters? [Measurability, Spec §SC-002]
- [x] CHK015 - Is SC-006 clearly marked as the lead's remaining real-run step and not claimed by the mock evidence? [Acceptance Criteria, Spec §SC-006]
- [x] CHK016 - Is the cap constant acceptance checkable without running a provider? [Measurability, Spec §SC-005]

## Scenario Coverage

- [x] CHK017 - Are requirements defined for interruption at each campaign point (before send, after send, after result)? [Coverage, Spec §US3]
- [x] CHK018 - Are requirements defined for a refused plan after its repair turn (no offline planner)? [Coverage, Spec §Edge Cases]
- [x] CHK019 - Are requirements defined for the person's resolution of a held request, including the duplicate-charge acknowledgement? [Coverage, Spec §FR-006]
- [x] CHK020 - Are Qwen failures and truncations covered without any automatic resend or provider switch? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK021 - Are privacy requirements explicit about the key, account labels, prompts and raw replies in evidence? [Security, Spec §FR-003, §FR-014]
- [x] CHK022 - Is "no unintended network" specified for dry run and mock mode? [Security, Spec §SC-004, §FR-010]
- [x] CHK023 - Are durability requirements (resume from the work directory, single workspace commit) specified? [Durability, Spec §FR-007, §FR-015]
- [x] CHK024 - Is mock labelling required for every output shape? [Honesty, Spec §FR-010]

## Dependencies & Assumptions

- [x] CHK025 - Is the dependency on the unmerged MG-633 branch and the unrecorded MG-641 predecessor documented as a divergence? [Dependency, Spec §Background]
- [x] CHK026 - Are prior regression suites that must stay green named (connect test, campaign, prompt kit, judge)? [Dependency, Plan §Technical Context]
- [x] CHK027 - Is the assumption about the expected real cost sourced (pilot P1a, strategy estimate)? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
