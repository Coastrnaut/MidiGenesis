# Review Checklist: MG-1366 empty and cut-off replies

**Purpose**: Requirements quality for provider safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness and Clarity

- [ ] CHK001 Are the exact stop and content conditions of an "empty" reply stated? [Clarity, Spec FR-001]
- [ ] CHK002 Are the exact conditions of a "cut-off" reply stated, including tool calls? [Clarity, Spec FR-002, US2]
- [ ] CHK003 Is it stated what happens to the reported usage of both failures? [Completeness, Spec FR-001, Clarifications]

## Consistency

- [ ] CHK004 Are features that today continue or report a cut-off reply (plan continuation, long plan outline) required to keep their behaviour and codes? [Conflict, Gap]
- [ ] CHK005 Is the refusal stop kept apart from the empty rule? [Consistency, Spec Edge Cases]
- [ ] CHK006 Is AC-2 stated as existing, with the guard that covers it? [Scope, Spec "What already exists"]

## Replay and Safety

- [ ] CHK007 Is it stated that recorded replies are not normalised again on replay? [Replay, Spec FR-003, US2 scenario 3]
- [ ] CHK008 Are tests limited to scripted replies that never count as real models? [Safety, Spec FR-005]
- [ ] CHK009 Is the meaning of "its own failure type" fixed? [Clarity, Spec Assumptions]
