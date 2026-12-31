# Research: MG-5373

## Where the notes of a part come from

- Decision: compare names only.
- Rationale: in the default mode the random stream of a cell is keyed by the names of the part and the section (`include/midigenesis/mgl/compiler.h`, `CellSeedKeys::Name`). A part whose name stays keeps its stream wherever it stands.
- Alternatives considered: comparing the notes before and after. That would also report what other edits changed, and it needs a second compile.

## What today's warning does wrong

- `src/cli/mgl_cli.cpp` compares place by place and leaves out names that the song has. With A, B and a plan X, A, B it says "part 1 is X here but A in the base song", although A kept its notes. A renamed part that moved to a
  place past the end of the song isn't reported at all.

## Where the rule lives

- Decision: in the plan library, beside the other rules about plans.
- Rationale: MG-5374 shows the same in two windows. The windows can't use code of the command.
- Alternatives considered: a diagnostic of the compile itself. It would appear in every caller, change recorded diagnostics and need a severity there; more than this feature asks for.
