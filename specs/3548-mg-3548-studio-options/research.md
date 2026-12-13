# Research: No studio option is dropped

## R1 Where to check

- Decision: one check against the parameter schema after the existing mapping.
- Rationale: the schema is complete for every command, the mapping is not. A command added later needs no line in the mapping.
- Alternatives considered: adding the missing options to the mapping by hand; the next one would be forgotten again.

## R2 Who uses dropped options today

- Decision: no documented use changes.
- Rationale: all catalog examples, the tests, the guides and the experiment scripts were compared with the parameter lists by a script on 2026-12-12. Hits were other programs' commands
  or plans of commands that were built differently.
- Alternatives considered: a warning instead of a refusal; a script would not see it.
