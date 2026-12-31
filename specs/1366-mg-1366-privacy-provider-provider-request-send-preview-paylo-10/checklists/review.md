# Review Checklist: MG-1366 empty and cut-off replies

**Purpose**: Requirements quality for provider safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness and Clarity

- [ ] CHK001 Are the exact stop and content conditions of an "empty" reply stated? [Clarity, Spec FR-001] - met by FR-001 (stop end_turn/stop_sequence/none, no non-blank text, no tool call).
- [ ] CHK002 Are the exact conditions of a "cut-off" reply stated, including tool calls? [Clarity, Spec FR-002, US2] - met by FR-002 and US2 scenario 2 (tool calls stay with MG-1954).
- [ ] CHK003 Is it stated what happens to the reported usage of both failures? [Completeness, Spec FR-001, Clarifications] - met by FR-001 (usage kept) and Clarifications Q2 (budget charges both).

## Consistency

- [ ] CHK004 Are features that today continue or report a cut-off reply (plan continuation, long plan outline) required to keep their behaviour and codes? [Conflict, Gap] - met after fix: new FR-005 and an Edge Cases line keep MG-1128 and long-plan behaviour and codes.
- [ ] CHK005 Is the refusal stop kept apart from the empty rule? [Consistency, Spec Edge Cases] - met by Edge Cases (refusal stays a refusal).
- [ ] CHK006 Is AC-2 stated as existing, with the guard that covers it? [Scope, Spec "What already exists"] - met by "What already exists" (MG-2153, test names).

## Replay and Safety

- [ ] CHK007 Is it stated that recorded replies are not normalised again on replay? [Replay, Spec FR-003, US2 scenario 3] - met by FR-003 and US2 scenario 3.
- [ ] CHK008 Are tests limited to scripted replies that never count as real models? [Safety, Spec FR-006] - met by FR-006 (renumbered in the analyze fixes).
- [ ] CHK009 Is the meaning of "its own failure type" fixed? [Clarity, Spec Assumptions] - met by Assumptions (own stable code, kind MalformedResponse).

Reopened 2026-12-31: the specification changed. To be judged again by a reader.
