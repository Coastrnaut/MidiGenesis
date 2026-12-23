# Records Checklist: Factory reply cut off at the output limit (MG-3912)

**Purpose**: check that the requirements for the class, the stored text and the resend rule are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the code is done.

## Class rule

- [x] CHK001 Are the exact stop reasons that count as cut off listed? [Clarity, Spec §FR-001] — FR-001: max_tokens and model_context_window_exceeded
- [x] CHK002 Is it stated which stop reason decides when a reply has several turns? [Clarity, Spec §FR-005] — FR-005 for one reply; FR-008 and FR-009 for a continued one
- [x] CHK003 Is the case without a reported stop reason defined? [Coverage, Spec §Edge Cases] — Edge Cases: read as end_turn, as today
- [x] CHK004 Is the case defined in which Claude Code reports an error instead of a cut-off reply? [Coverage, Spec §Edge Cases] — Edge Cases: the error keeps its class
- [x] CHK005 Is the effect on the rest of the run stated? [Completeness, Spec §FR-001] — FR-001: the run goes on; second clarification

## Stored facts

- [x] CHK006 Is it stated what is stored with text and what without text? [Completeness, Spec §FR-002] — FR-002: reply.txt, sha256 and turn count, or neither
- [x] CHK007 Is joining of several turns excluded for a cut-off reply without a conflict with the existing join rule? [Consistency, Spec §FR-002] — FR-002 forbids the join; the edge case says which turn is stored; FR-013 is the join rule for an allowed continuation
- [x] CHK008 Are all places named in which a cut-off attempt must not count as finished? [Completeness, Spec §FR-004] — FR-004: envelope, bench part, song record, import

## No resend

- [x] CHK009 Are all commands named that must not send the cell again? [Completeness, Spec §FR-003] — FR-003: run, resume, interleave
- [x] CHK010 Is the one way to a new attempt named in the text the person sees? [Clarity, Spec §FR-003] — FR-003: the next action names factory rerun --cell N

## Unchanged behaviour

- [x] CHK011 Can "exactly as before" be checked objectively? [Measurability, Spec §FR-005, §SC-003] — SC-003 with its named exception, and Story 2, scenario 2 (same fields and values)
- [x] CHK012 Is the one changed earlier outcome (a cut-off reply without text was failed) stated openly? [Assumption, Spec §Assumptions] — first assumption
- [x] CHK013 Is it stated what happens to records written before this feature? [Assumption, Spec §Assumptions] — second assumption

## Continued answers

- [x] CHK014 Is it stated how a continued answer is recognised, and which case of several lines is harmless? [Clarity, Spec §FR-008] — FR-008 lists five signs; the message id clarification names the harmless case
- [x] CHK015 Is it limited which process may be ended, and when? [Safety, Spec §FR-010] — FR-010: the process the factory started and its children, at the synthetic message
- [x] CHK016 Are facts that the stream does not give kept apart from given ones? [Completeness, Spec §FR-011] — FR-011 "when given"; data model: null
- [x] CHK017 Is it defined when several texts count as one song without a guess? [Clarity, Spec §FR-013] — FR-013 and FR-014 list the cases; every other case is held
- [x] CHK018 Can "existing plans keep their hash" be checked? [Measurability, Spec §FR-012, §SC-005] — SC-005: compare labels and hashes
- [x] CHK019 Is a second request spent only with a visible approval? [Safety, Spec §FR-012] — FR-012: shown by plan and consent and part of the hash

## Readers of the text

- [x] CHK020 Is it named which steps read an attempt's text, and which text each uses? [Completeness, Spec §FR-016] — FR-016 lists the four readers and the one rule
- [x] CHK021 Does every way the joined text can be wrong have its own refusal? [Coverage, Spec §FR-017] — FR-017: unresolved, missing, wrong sha256
- [x] CHK022 Is a silent use of the raw reply excluded? [Safety, Spec §FR-016] — FR-016 last sentence; SC-006 checks it
- [x] CHK023 Is the unchanged case stated so that it can be compared? [Measurability, Spec §FR-018] — Story 5, scenario 3: byte for byte as before
- [x] CHK024 Is the source of the limit error's wording named, and its limit? [Assumption, Spec §FR-019] — the first assumption names the public report and the real streams that have the same wording

- [x] CHK025 Is the exception for Claude Code's own message bounded so that a real model swap is still found? [Safety, Spec §FR-025] — FR-025: exactly `<synthetic>`; every other name counts, also in the same stream (edge case)
- [x] CHK026 Is it stated what the record of a limit error holds and what the person is told? [Completeness, Spec §FR-019] — FR-019 and the data model: replies, tokens, text; lower effort, no rerun offer
- [x] CHK027 Is it stated what counts as a reply when Claude Code writes a message of its own? [Clarity, Spec §FR-019] — FR-019: no reply, no turn, no file; its words only as the reason. The edge case on `<synthetic>` says the same
- [x] CHK028 Is the warning bounded so that a plan with it and one without it can be compared? [Measurability, Spec §FR-027] — FR-027 names what stays the same: requests, run.json, plan hash, defaults; Story 4, scenario 7 compares them
- [x] CHK029 Is it stated which gaps in the BAR numbers hold a song and which do not? [Clarity, Spec §FR-022] — FR-022: only at a seam, not in copied patterns, not elsewhere; lost last bars needed one more sentence
- [x] CHK030 Is it stated what a person sees and gives before a join counts as accepted, and what stays unchanged? [Completeness, Spec §FR-023] — FR-023: every seam, name and sha256; the record does not change; Story 5, scenario 6 has the wrong sha256
- [x] CHK031 Is every place named that must say that a song came in several replies? [Completeness, Spec §FR-024] — FR-024: attempt, bench part, envelope, header, index note
- [x] CHK032 Is it stated for every kind of seam whether the person is warned, and what happens when the line number is not certain? [Coverage, Spec §FR-021] — FR-021: inside a line and at a line end warn, a repeat does not and why; without a certain number the line is quoted

## Notes

- `/speckit-implement` reads the marks and does not change them.
- Reviewed item by item against spec.md, plan.md and the contract on 2026-12-22; all met, no change to the spec needed.
- CHK002, CHK007 and CHK011 were judged again and CHK014 to CHK019 added for the extension on the same day.
- CHK020 to CHK024 were added and judged for the second extension on the same day; CHK002 and CHK011 still hold.
- CHK027 and CHK028 were added and judged after the lead's two points of the same day.
