# Research: a copy of the plan

- **Decision**: the copy is made by the same writer as the project's (`writeTextAtomic` with its copy). **Rationale**: the order; the older copy is replaced whole, never in part.
  **Alternatives**: a copy with a number or a time in its name (a new habit, and files that nobody clears away).
- **Decision**: a copy only when the text changes. **Rationale**: a change of the project alone (for example a bar made anew) writes the plan again in the standard form, which is
  the same text from the second time on. A copy each time would replace the hand-written plan with a copy of the present one. **Alternatives**: always, as for the project.
- **Decision**: the copy that a failed save made is taken back, except when the plan itself can't be put back. **Rationale**: "both files are as before" must be true of the copies too
  (MG-4759); but a copy that is the only place of the earlier plan must stay.
- **Known limit**: a stop between the copy and the replacement of the plan, or while a failed save puts the files back, leaves the present plan as its own copy. The project
  has the same limit; closing it needs a second unfinished-save note.
- **MG-5271 FR-009** says that a save that works leaves the folder "as before this change". The plan's copy is now one file more. Amendment 001 of MG-5271 says so.

## Could the comments stay in the changed plan? (asked by the order, not built)

Read, not tried: `src/mgl/lexer.cpp`, `include/midigenesis/mgl/ast.h`, `transaction.h`, `format.cpp`.

- **Today**: the reader skips comments and only counts them. The plan is then written anew from what was read, so no comment, blank line or order of words survives.
- **What helps**: every statement knows where it begins in the text (line, column, byte). The changes are few and small: a theme's notes, chords of a harmony, a track's settings, and
  bars made anew. Each changes one statement, or none.
- **What is missing**: where a statement ends, and the place for one that is new.
- **A way**: copy the person's text and replace only the statements that differ between the plan before and after by their standard form. Then read the result again and compare
  it with the changed plan (`sameAst` exists); if it differs, write the standard form as today.
- **Judgement**: yes, it can be done for text plans, with a safe way back, and it is worth an id of its own. Comments inside a changed statement would still go, so PLAN.bak stays
  needed. The size is guessed as one middle-sized feature; the open risk is a value that a statement takes from a line above it. Not for JSON plans, which have no comments.
