# Retry Policy Requirements Quality Checklist: MG-372 Retry policy

**Purpose**: Unit tests for the requirements of the retry policy (failure classes, bounded chains, explicit retries,
pauses, accounting, persistence). Standard depth; audience: lead reviewer before merge.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is every provider failure kind assigned to exactly one class, including unknown statuses? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK002 - Are the exact HTTP statuses that count as transient listed, with 504 and 529 explicitly excluded? [Completeness, Spec §FR-002]
- [x] CHK003 - Is "proven unsent" defined by a closed list of conditions rather than a judgment? [Clarity, Spec §FR-002, Assumptions]
- [x] CHK004 - Are the task status and attempt state after each decision specified? [Completeness, Gap → data-model.md]
- [x] CHK005 - Are requirements defined for wait-and-retry after an MG-493 pause joining the same chain? [Completeness, Spec §FR-014]

## Requirement Clarity

- [x] CHK006 - Are the automatic maximum and the hard maximum both quantified with defaults and allowed ranges? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "attempt number" defined from stored links so that it is reproducible after reopening? [Clarity, Spec §FR-007]
- [x] CHK008 - Is the double-charge acknowledgement rule stated for billable and non-billable ambiguous retries? [Clarity, Spec §FR-003, US2]

## Requirement Consistency

- [x] CHK009 - Is the never-retry rule for 429/spend/529 consistent with MG-493 (same reasons and choices, no account switch)? [Consistency, Spec §FR-004]
- [x] CHK010 - Is the ambiguous-outcome handling consistent with the MG-341 pending decisions and choices? [Consistency, Spec §FR-003]
- [x] CHK011 - Is the intentional difference from the official SDK default retry set (which retries 429 and timeouts) recorded with rationale? [Consistency, research.md Decision 1]
- [x] CHK012 - Does the single-retry-point rule state how the in-memory MG-176 retry loop relates to this durable policy? [Consistency, research.md Decision 3]

## Acceptance Criteria Quality

- [x] CHK013 - Are request counts per scenario (429, 529, spend, timeout, persistent 5xx) stated as exact numbers? [Measurability, Spec §SC-001..SC-003]
- [x] CHK014 - Is "persisted accounting" defined as specific compared quantities (attempts, links, numbers, decisions, totals)? [Measurability, Spec §FR-012, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are fork prevention (one successor per attempt) and retries of non-latest attempts addressed? [Edge Case, Spec §FR-010]
- [x] CHK016 - Are budget refusal of an automatic retry and its resulting task state specified? [Exception Flow, Spec §FR-011, US1-3]
- [x] CHK017 - Are failures reported for attempts that are not dispatched specified to change nothing? [Edge Case, Spec Edge Cases]
- [x] CHK018 - Are persistence failure (saving failing) and read-only projects covered for every write? [Recovery, Spec Edge Cases]
- [x] CHK019 - Is cancellation (MG-371) specified to stop without any retry or offer? [Coverage, Spec §FR-005, US4]

## Non-Functional, Privacy and Human Control

- [x] CHK020 - Are decision records limited to codes and identifiers (no prompt, response, key or personal path)? [Privacy, Spec §FR-013]
- [x] CHK021 - Is it explicit that only a person may authorise an explicit retry and that reopening sends nothing? [Human control, Spec §FR-011, §FR-012]
- [x] CHK022 - Is the "no waiting in core" requirement stated so that no hidden timer can send later? [NFR, Spec §NFR-001]
- [x] CHK023 - Are lock and revision invariants unaffected (the policy never writes musical state)? [Coverage, Gap: implied by FR-008; plan states no score writes]
- [x] CHK024 - Is regression preservation of MG-177/MG-341/MG-493 behaviour stated as a requirement? [Regression, Spec §NFR-003]
- [x] CHK025 - Is the evidence distinction (mock providers only, no real request) stated? [Evidence, plan Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Gaps resolved during generation: CHK004 (states moved into data-model.md), CHK012 (research Decision 3).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; classified bounded retries, frozen-base parallel workers with a single writer and shared budget, durable critique iterations, staged full-song variants and the three-mode session gate cross-checked against tests.
