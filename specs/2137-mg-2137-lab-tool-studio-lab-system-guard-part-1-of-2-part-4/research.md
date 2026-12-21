# Research: A renamed lab output field fails its reader's contract test

## Which reader fields are guarded today

- **Decision**: guard the fields that `tools/evidence/entries/e04.cpp`, `e09.cpp`, `e11.cpp` and `e63.cpp` ask for by name in
  `lab plant` labels, `lab detect`, `lab rank` and `lab arm`.
- **Rationale**: these readers stop, or drop a row, when a key is missing. Their own tests use planted or recorded outputs
  ("condition 9"), which keep the old name after a rename.
- **Alternatives considered**: comparing with the output schema of the command catalogue. Rejected: a rename changes the
  schema in the same edit, and the schema lists only part of the fields (`ranking` is an open object there).

## How the outputs are made

- **Decision**: call the studio commands in process.
- **Rationale**: the same code as the program, no process start, and a copy of the parsed output can be changed in memory.
- **Alternatives considered**: a CMake script over the program. Rejected: renaming keys in nested JSON is long in CMake.

## Proving the check can fail

- **Decision**: rename every listed field in the test itself, one at a time, and require a refusal that names that field.
- **Rationale**: a check that never fails would otherwise go unnoticed. The rename in the product itself is done once by hand
  and recorded in quickstart.md.
