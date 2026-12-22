# Records Checklist: Factory reply cut off at the output limit (MG-3912)

**Purpose**: check that the requirements for the class, the stored text and the resend rule are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the code is done.

## Class rule

- [x] CHK001 Are the exact stop reasons that count as cut off listed? [Clarity, Spec §FR-001] — FR-001: max_tokens and model_context_window_exceeded
- [x] CHK002 Is it stated which stop reason decides when a reply has several turns? [Clarity, Spec §FR-005] — FR-005: only the final one
- [x] CHK003 Is the case without a reported stop reason defined? [Coverage, Spec §Edge Cases] — Edge Cases: read as end_turn, as today
- [x] CHK004 Is the case defined in which Claude Code reports an error instead of a cut-off reply? [Coverage, Spec §Edge Cases] — Edge Cases: the error keeps its class
- [x] CHK005 Is the effect on the rest of the run stated? [Completeness, Spec §FR-001] — FR-001: the run goes on; second clarification

## Stored facts

- [x] CHK006 Is it stated what is stored with text and what without text? [Completeness, Spec §FR-002] — FR-002: reply.txt, sha256 and turn count, or neither
- [x] CHK007 Is joining of several turns excluded for a cut-off reply without a conflict with the existing join rule? [Consistency, Spec §FR-002] — FR-002 forbids the join; the edge case says which turn is stored
- [x] CHK008 Are all places named in which a cut-off attempt must not count as finished? [Completeness, Spec §FR-004] — FR-004: envelope, bench part, song record, import

## No resend

- [x] CHK009 Are all commands named that must not send the cell again? [Completeness, Spec §FR-003] — FR-003: run, resume, interleave
- [x] CHK010 Is the one way to a new attempt named in the text the person sees? [Clarity, Spec §FR-003] — FR-003: the next action names factory rerun --cell N

## Unchanged behaviour

- [x] CHK011 Can "exactly as before" be checked objectively? [Measurability, Spec §FR-005, §SC-003] — SC-003 and Story 2, scenario 2 (same fields and values)
- [x] CHK012 Is the one changed earlier outcome (a cut-off reply without text was failed) stated openly? [Assumption, Spec §Assumptions] — first assumption
- [x] CHK013 Is it stated what happens to records written before this feature? [Assumption, Spec §Assumptions] — second assumption

## Notes

- `/speckit-implement` reads the marks and does not change them.
- Reviewed item by item against spec.md, plan.md and the contract on 2026-12-22; all met, no change to the spec needed.
