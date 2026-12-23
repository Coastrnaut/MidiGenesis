# Research: MG-1787

## R1 Strict or loose rule
- Decision: strict ("last extension is one of the format's own"), case-insensitive.
- Rationale: one sentence a reader can follow; the AC's fail mode is a misleading name; the only repository caller
  (r6_studio_analyze.cmake:195) already matches.
- Alternatives: refuse only another format's extension (rejected: `.txt` and no extension still mislead).

## R2 Where the check runs
- Decision: in `cmdExport` before the inside-workspace and exists checks (ws_cli.cpp:574-581).
- Rationale: "target absent" must hold whatever is on disk, and an existing target with --overwrite must not be replaced.

## R3 Planted fault without a product switch
- Decision: the test simulates the outcome of the skipped step (a written file at the mismatched name, exit 0) and requires its
  verdict to fail.
- Rationale: the product must not carry a switch that disables a guard.
