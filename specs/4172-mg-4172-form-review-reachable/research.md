# Research: MG-4172

## R1 Ownership (AC-1)
- Decision: no id owns a surface for the MG-214 review; MG-4172 adds it (spec, Ownership decision).
- Read: ledger entries MG-214, MG-920, MG-3868, MG-2376; `src/cli/studio/*`, `src/mcp/tools/*`; the only caller of
  `analyseForm` outside tests is the form specialist role.
- Alternative: extend MG-920's `form-score` with the review. Rejected: a different analysis of a different input (an
  SMF), and its output contract is frozen by MG-920's equivalence to E02.

## R2 Input of the library on each route
- Decision: command: the song version with its plan and intent constraints (`buildSnapshot` as the role context does);
  MCP: the opened project with plain names (MG-3551) and no intent constraints (MCP projects carry none).
- Consequence: the two routes give the same review text for a song with plain names and no form intent constraint
  (the case of SC-001); otherwise each gives the library's review of its own input. Spec clarification 5 is narrowed
  to that (plan step).
- Alternative: drop the song's constraints on the command too, for equal routes. Rejected: it would hide the song's
  own recurrence checks, which the library reviews.

## R3 Offline
- Decision: default `RoleContext` (no provider): `analyseForm` consults none, so commentary stays empty.

## R4 Failure mapping
- Decision: `orch.form.no_sections` is the failure code on both routes (exit 5 on the command line, the validation
  class); unknown ids keep the MCP tools' codes (`mcp.workspace.unknown_project`, `mcp.workspace.unknown_candidate`,
  `mcp.inspect.not_open`).

## R5 Generated lists
- Decision: regenerate with each list's own `--write` command in the shared build; owed with the run (not by hand).
