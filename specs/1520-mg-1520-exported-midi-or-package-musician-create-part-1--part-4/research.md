# Research: midi-export creates its folder

## R1 Where to make the folders

- Decision: in the export function, behind an option that is off.
- Rationale: only the function knows when all checks have passed; a command that makes folders first leaves them behind after a refusal.
- Alternatives considered: `create_directories` in the command, as `export` does. Rejected: it leaves empty folders after a refusal.

## R2 What may be removed after a failure

- Decision: only folders this export made, deepest first, and only while they are empty.
- Rationale: another program may have put a file there meanwhile.
