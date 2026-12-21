# Provider Requirements Checklist: Prompt caching, batch route and uncached-equivalent counters

**Purpose**: Review the spending, consent, privacy, no-resend and counter requirements before tasks and analyze
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-writing criterion met, not that code exists. This list replaces
the first one, which was ticked in bulk against a spec that covered part of AC-1.

## Completeness

- [x] CHK001 Is exactly what gets the cache mark specified, and what does not? [Completeness, Spec §FR-002]
- [x] CHK002 Are all batch refusals named with their condition and whether the route was contacted? [Completeness, Contract]
- [x] CHK003 Is every amount the offer must state listed? [Completeness, Spec §FR-009]
- [x] CHK004 Is what the batch record keeps, and never keeps, specified? [Privacy, Spec §Key Entities, Data model]
- [x] CHK005 Is the consent a batch needs tied to a destination and model? [Completeness, Spec §FR-007]
- [x] CHK006 Is it specified which requests the window's counter covers? [Completeness, Spec §FR-017]

## Clarity

- [x] CHK007 Is the uncached-equivalent cost defined so that two readers compute the same number? [Clarity, Spec §FR-018]
- [x] CHK008 Is "accepted" defined, and separated from the opt-in setting? [Clarity, Spec §Clarifications, §FR-010]
- [x] CHK009 Is the unknown-cost case defined for the new batch and for earlier unpriced requests? [Clarity, Spec §FR-008]
- [x] CHK010 Is the price used for the batch cost check stated? [Clarity, Spec §FR-007]

## Consistency

- [x] CHK011 Do the allowance requirement and its scenario agree on what is refused and what is not? [Consistency, Spec §FR-019, §US3-5]
- [x] CHK012 Are the no-silent-switch, offline-default and no-resend rules kept throughout? [Consistency, Spec §FR-012, §FR-016]
- [x] CHK013 Is caching-off compatibility stated the same way for bytes and fingerprints? [Consistency, Spec §FR-003, §US1-4]

## Coverage

- [x] CHK014 Are the states after a submission (refused, unknown, partly finished, cancelled) each given a booking rule? [Coverage, Spec §FR-015]
- [x] CHK015 Is work submitted but not yet booked addressed in the limit checks? [Coverage, Gap]
- [x] CHK016 Are untrusted replies and personal data in a batch addressed? [Security, Spec §FR-013, §FR-014]
- [x] CHK017 Is the provider's retention of batch data addressed? [Privacy, Gap]
- [x] CHK018 Are the lower and upper size of a batch specified? [Edge Case, Spec §Edge Cases]

## Measurability and scope

- [x] CHK019 Does each acceptance criterion map to one named test and a step whose removal makes it fail? [Measurability, Spec §SC-001 to §SC-004]
- [x] CHK020 Is what is left out named, with its effect on what the person sees? [Scope, Spec §Assumptions]

## Review record

Each item was read against the spec, plan, data model and contract on 2026-12-20, before the new code was written.

- Met as written: CHK001 to CHK004, CHK007, CHK008, CHK010 to CHK014, CHK016, CHK018 to CHK020.
- Not met at first, then fixed: CHK005 (FR-007 now ties consent to destination and model), CHK006 (FR-017 now names the
  requests covered), CHK009 (FR-008 now covers earlier unpriced requests), CHK015 (new FR-021), CHK017 (named in
  Assumptions as a condition of the live route).
- Read again after FR-022 and the cache prices were added: CHK002, CHK019 and CHK020 still hold (the control's text and
  its companion test are named, and Assumptions says what is left out).
