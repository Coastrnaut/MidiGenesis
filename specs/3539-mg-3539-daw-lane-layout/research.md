# Research: DAW lane layout

## R1 A layout as a file

- Decision: One JSON file with a fixed field order, as the project's other formats.
- Rationale: Text the musician can read, with a strict check; a form in the window can edit the same file later.
- Alternatives considered: A database entry: cannot be shared between machines as simply.

## R2 Shipped layouts in the program

- Decision: The two layouts are part of the program text and pass the same check as a file.
- Rationale: They cannot get lost on installation.
- Alternatives considered: Files beside the program.
