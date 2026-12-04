# Merge-gate Checklist: Spend safety (MG-833, R6-257)

**Purpose**: Requirements-quality review (build + gui domain sets) before tasks and implementation
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)
**Audience/depth**: autonomous feature agent and the lead at merge; merge gate; scope this feature (out of scope per P2)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative cases (limit refusal, save failure before and after sending)? [Completeness, Spec §US1-US3]
- [x] CHK002 Are requirements stated for both AI entry points (composer session and AI song flow), not only the composer? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 Is the behaviour without a song workspace (legacy mode) specified for limits and for the panel? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is the reopen behaviour for a request whose outcome was never recorded specified (uncertain, charged, not resent)? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "session" for the limits defined so a tester knows when the counts reset? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK006 Are the success criteria measurable with exact counts (0 sends, exactly 1 send, 2 attempts, sum to the micro-unit)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK007 Is "worst-case cost" tied to a defined source (the person's prices and the request's maximum output)? [Clarity, Spec §US1]
- [x] CHK008 Is "the stricter of each limit" unambiguous, including how 0 (= unlimited) combines? [Clarity, Spec §FR-002, data-model.md]

## Requirement Consistency

- [x] CHK009 Do the requirements agree with the Clarifications (0 USD, offline only, no new spend) and with plan Assumptions (record-only period, separate entry-point limits)? [Consistency]
- [x] CHK010 Is the no-resend rule consistent across limit refusal, record failure and recovery requirements? [Consistency, Spec §FR-003, §FR-007]

## Error and exit-code semantics

- [x] CHK011 Is it stated that no new failure or exit codes are introduced and which existing codes the refusals reuse? [Spec §FR-003; plan §Error semantics; contract item 8]
- [x] CHK012 Is the text the person sees for each refusal specified (which limit stopped it, "nothing was sent", the save failure)? [Clarity, Spec §US1, §FR-006, §FR-008]

## Traceability

- [x] CHK013 Does every acceptance scenario map to one of the three named tests, and is the evidence file named? [Traceability, plan §Test design, quickstart.md]

## Constraints

- [x] CHK014 Are the Qt-free core, offline default, privacy of records (no prompts, answers, credentials, paths) and no credentials in evidence stated? [Spec §FR-010..FR-012]

## Accessibility (gui)

- [x] CHK015 Are keyboard path, non-colour cues and screen-reader names required for the panel and any changed control? [Coverage, Spec §US2-4]
- [x] CHK016 Are status messages required to be plain text (non-colour cue) for refusals and save failures? [Gap, Spec §US1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
