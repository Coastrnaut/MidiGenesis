# Cancel Aftermath Requirements Quality Checklist: MG-2725

**Purpose**: Unit tests for the requirements of the round change summary, uncertain-call verification and mute timing (old route, no-send proof rules, privacy, timing, test planting, traceability)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all three round fields (revision count, note diff, rendered change) defined with their content and bounds? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK002 Is what a rolled-back round records (its evaluated proposal) specified, not only kept rounds? [Completeness, Spec §Assumptions]
- [ ] CHK003 Are all three verification outcomes (completed, not sent, held) defined with the proof each needs? [Completeness, Spec §FR-007..FR-009]
- [ ] CHK004 Is the record of a reconciliation (transaction, event, proof named) specified? [Completeness, Spec §FR-010]
- [ ] CHK005 Is the trigger of verification (who starts it, where) specified? [Completeness, Spec §FR-011]
- [ ] CHK006 Is the outcome for the later generation result after a mute (candidate, main unchanged) specified? [Completeness, Spec §FR-013]

## Requirement Clarity

- [ ] CHK007 Is "rendered change" defined in observable terms (what is rendered, what is compared)? [Clarity, Spec §FR-003, §Assumptions]
- [ ] CHK008 Is a note's position and pitch in the diff defined unambiguously? [Clarity, Spec §Clarifications, §FR-002]
- [ ] CHK009 Is "acknowledged within 100 ms" defined with a start point, end point, clock and repetition count? [Clarity, Spec §Clarifications, §SC-005]
- [ ] CHK010 Is "never dispatched" proof defined precisely, including the no-link case? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK011 Are the note diff counts required to agree with the existing added/removed/modified counts? [Consistency, Spec §FR-002]
- [ ] CHK012 Is the note diff required to agree with the MG-498 candidate diff rule? [Consistency, Spec §Clarifications]
- [ ] CHK013 Is reconciliation consistent with the ledger rule that settled attempts never change (single, named exception)? [Consistency, Spec §FR-010, Plan §Summary 2]
- [ ] CHK014 Does the system-written reconciliation not conflict with the person-only retry/abandon decision? [Consistency, Spec §Clarifications, §FR-009]

## Old Route and Compatibility

- [ ] CHK015 Is reading and resuming an MG-374-era loop without the new fields required to behave exactly as before? [Coverage, Spec §FR-004, §SC-002]
- [ ] CHK016 Is it stated that old records are never rewritten and keep their bytes? [Completeness, Spec §Story 1 scenario 5]
- [ ] CHK017 Is it stated whether the schema version changes? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK018 Are existing MG-832 and MG-374 tests required to pass unchanged? [Coverage, Spec §FR-014, §SC-006]

## No Send, No Resend

- [ ] CHK019 Is it required that verification sends nothing under every outcome? [Completeness, Spec §FR-006]
- [ ] CHK020 Is it required that no automatic send, retry or provider switch follows verification? [Completeness, Spec §FR-011]
- [ ] CHK021 Is a cancelled-in-flight call required to stay unsent when the person's next request goes out? [Coverage, Spec §Story 2 scenario 6]
- [ ] CHK022 Is a mute required not to cancel, delay or resend the generation request? [Coverage, Spec §FR-013]
- [ ] CHK023 Is asking a provider about a request explicitly excluded as a source of proof? [Assumption, Spec §Assumptions]

## Edge Cases

- [ ] CHK024 Are diff-limit overflow, empty proposals and rendering failures specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK025 Are unknown receipt usage, unlinked receipts and read-only workspaces specified for verification? [Edge Case, Spec §Edge Cases]
- [ ] CHK026 Are idempotency and non-uncertain attempts specified? [Edge Case, Spec §FR-010, Story 2 scenarios 4-5]
- [ ] CHK027 Are a locked-track mute and a mute racing the result commit specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK028 Is the cancelled-round case (no record for the stopped round) specified? [Edge Case, Spec §FR-005]

## Privacy and Honesty

- [ ] CHK029 Is it required that no new field holds prompts, responses, credentials or paths? [Non-Functional, Spec §FR-014]
- [ ] CHK030 Are mock attempts required to stay labelled mock and never count as real results? [Non-Functional, Spec §Edge Cases]
- [ ] CHK031 Is the fingerprint stated to identify, not judge, the music? [Non-Functional, Spec §Assumptions]

## Acceptance Criteria and Test Planting

- [ ] CHK032 Are tests required to use scripted providers and planted workspaces only (zero outbound, 0 USD)? [Measurability, Spec §FR-014]
- [ ] CHK033 Is each success criterion stated with a number that a test can check? [Measurability, Spec §SC-001..SC-006]
- [ ] CHK034 Does each AC name its test and a planted fault that makes it fail (MG-832 behaviour reverted)? [Traceability, Plan §Constitution Check V, Quickstart §4]

## Scope and Traceability

- [ ] CHK035 Does every AC map to stories, FRs and SCs? [Traceability, Spec §Traceability]
- [ ] CHK036 Is the GUI part named as a split with its files and slot, not left implicit? [Scope, Plan §Splits]
- [ ] CHK037 Are dependencies on MG-832, MG-374, MG-485, MG-339/341 and MG-498 named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
