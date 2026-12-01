# Research: MG-420 Note creation

Full notes: docs/round3/research/note-creation.md. Sources: S568, S569.

## Decision 1: A visible draw tool

- Decision: Draw tool toggled with B (S568) and shown in the mode text; select tool remains the default.
- Rationale: separates creation from selection so a click on empty space never creates notes by accident.
- Alternatives: double-click to create; modifier-held drawing.

## Decision 2: Defaults

- Decision: start on the grid at or before the pointer, default length one grid step (one beat without snapping),
  velocity of the last selected or drawn note (initially 100); drag to lengthen (S569).
- Alternatives: fixed 1/16 length and velocity 100; free placement.

## Decision 3: One edit per gesture through the existing path

- Decision: a new Create edit kind validated and applied like the others via the EditSink.
- Rationale: one undo step, lock and scope checks at apply (round-3 transactional edit rule).
