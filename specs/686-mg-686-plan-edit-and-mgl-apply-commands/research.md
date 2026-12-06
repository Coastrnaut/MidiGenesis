# Research: Plan edit and MGL apply commands (MG-686)

## R1 One validation path
- Decision: `mgl::checkPlan` (parse + generator-free compile stages) then `mgl::lintPlan`.
- Rationale: MG-831 made `checkPlan` the one validation shared by `midigenesis mgl validate`, MCP `mgl.validate` and the
  studio check; `mgl validate --lint` runs the lint after it. Same findings everywhere.
- Alternatives: parsing in the handler (duplicate rules, rejected).

## R2 One compile path
- Decision: `ws::compilePlan` on a person's `DocumentBridge` (the path the studio's MGL panel uses).
- Rationale: no second compile implementation; locks kept or refused by the compiler and the service; two-version
  storage of plan-declared locks comes for free.
- Alternatives: `mgl::compile` + `commitEnvelope` in the handler (second path, rejected).

## R3 Compile guard in a single command
- Decision: `ws::compileGuard` with `dryRunCurrent = true` (the command previews and commits in one call) and
  `confirmed = --replace`.
- Rationale: the guard's purpose (never silently replace hand edits) holds; `--base-revision` binds the commit to the
  reviewed version.

## R4 Equality basis for FR-008
- Decision: compare the apply's music hash (score hash without the `mgl.plan` mirror key) with the score hash of
  `midigenesis_ws import` of the project written by `midigenesis mgl compile --project`.
- Rationale: the compiled project carries no plan, so the imported envelope has plan state none; only the music can
  be equal.

## R5 Exit mapping
- Decision: parse failures 4, validation/lint errors 5, per `mgl::cliExitCode`; `studio.parse.mgl` /
  `studio.validation.mgl` codes; `ws.plan.*` exact mappings added to `exitCodeFor` (no new exit number).
