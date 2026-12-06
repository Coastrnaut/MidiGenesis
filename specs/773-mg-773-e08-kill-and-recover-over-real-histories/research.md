# Research: E08

## R1 Workspace creation (probed on the main Release build, 2026-12-06)
- `studio info --project DIR` refuses an empty folder (`ws.cli.not_workspace`) and `--input FILE` holds the song in
  memory (revision ids change on every load; `export --format archive` refuses with `studio.host.no_persistent_store`).
  No studio command creates a workspace; the catalog publishes the setup step `create {project} --title ...` with
  `setup_host midigenesis_ws`.
- Decision: the runner's Context gets `setup_project(config, folder, title)` running exactly that step, recorded as an
  attempt of kind `setup`. Alternatives: subprocess in the analysis (rejected: breaks "product only through the
  runner"), a committed template workspace (rejected: schema-version bound binary fixture).

## R2 Kill by timeout
- `subprocess.run(timeout=...)` ends the child with TerminateProcess (abrupt). Probe: 6 commits of main-05 stopped at
  uniform(0.05, 0.066 s): the store reopened every time; the accepted revision read back with its content hash (the
  envelope's content_hash is the head's; the revision's own hash is `result.content_hash`).
- A `plan apply` takes about 65 ms on the slot machine, so stop moments are short; the runner passes the float timeout
  unchanged.

## R3 Operations reachable
- commit (`plan apply`), branch creation and `branch merge` are reachable; autosave is a GUI timer and `branch promote`
  needs an assistant candidate (`--candidate --hash`), so neither can be scripted: logged deviation.

## R4 MG-721
- `binomial_exact` and `rule_of_three` are on feat/mg-721-741-stats-critique; the test injects labelled stand-ins.
