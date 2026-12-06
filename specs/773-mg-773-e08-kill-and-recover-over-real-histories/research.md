# Research: E08

## R1 Workspace creation (probed on the main Release build, 2026-12-06)
- `studio info --project DIR` refuses an empty folder (`ws.cli.not_workspace`) and `--input FILE` holds the song in
  memory (revision ids change on every load; `export --format archive` refuses with `studio.host.no_persistent_store`).
  No studio command creates a workspace; the catalog publishes the setup step `create {project} --title ...` with
  `setup_host midigenesis_ws`.
- Decision: create workspaces through the runner's recorded setup call. First written as `setup_project` (`create`);
  at the merge of main the runner already had `workspace_import` (E60, `import SONG --into DIR`), so E08 uses that
  one and the song import is the history's first accepted revision. Alternatives: subprocess in the analysis (rejected: breaks "product only through the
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

## R5 Bounded development run (slot Release build, 2026-12-06; never of record)
- 3 calibration histories: median commit 0.058 s, draft commit 0.067 s, merge 0.073 s.
- 6 histories: 5 real process kills, 1 missed kill; every stopped write consistent (absent or fully present), no
  accepted revision lost, reopen median 0.034 s. A merge after a song replacement on main can be refused with a
  conflict (exit 7, nothing written); it is recorded as not accepted.
