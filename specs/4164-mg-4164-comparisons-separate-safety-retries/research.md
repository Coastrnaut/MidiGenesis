# Research: Answers after a safety stop as their own group

## Which outputs compare arms

- Decision: `factory cells --run`, `factory cells --check` and `mg_evidence backend-check` (lead, 2026-12-22).
- Rationale: a run is one arm (MG-3656, runs never pool); the cells export and its check are the per-arm figures research reads;
  backend-check is the one product check of an analysis plan over cell records. `factory status` already names the group
  (MG-4119). `mg_evidence run-report` is per song, not per arm.
- Alternatives: a new compare command over several runs (rejected: research reads the summaries; a new command would be a new
  public contract beyond the ledger row).

## How a cell is put in the group

- Decision: a new function `safetyGroupOf(runDir, cell)` beside `safetyStopOf`. Last attempt only. Only answers count: bench state
  done, or class `safety_retried` with a valid acceptance (the same test `withAcceptedJoin` uses). Mark sources in order: the
  record's `safety_stop` block, the bench's `safety_stop: true`, then for the Claude Code route (`settings.route` or the arm's
  route in the run's plan is `cli`, which covers old lines without a bench part) the stream read by `streamFacts` (safetyStop, refusalEvent or refusalRetries > 0, and not otherModel, as in
  `safetyStopOf`). A stream that is missing, empty, unreadable or over 64 MiB gives `safety_stop_unknown`.
- Rationale: one reading of Claude Code's output (MG-4119); the old-record path of AC-3. `safetyStopOf` reads the stream only for
  three failure codes, so it cannot decide an old normal-looking answer; the new function covers answers and leaves
  `safetyStopOf` (the rerun guard) unchanged.
- Alternatives: change `safetyStopOf` (rejected: it guards reruns and its answer for failed attempts must stay).

## Bytes of outputs without a group

- Decision: the export adds `group` only to marked lines; the check adds `groups` and `without_groups` only when a group count
  is above zero; the evidence report adds `safety_stop_groups` and the group totals only when any cell record has the mark.
- Rationale: AC-2 and AC-4; existing fixtures and frozen reports keep their sha256.

## The backend check rule

- Decision: `backend_check.safety_pooled` for a unit mixing marked and unmarked cells, unless the unit says
  `"safety_stop_group": "included"`; the report lists per unit `answered_after_safety_stop`, `safety_stop_unknown`, `included`.
- Rationale: listing alone could still be read as one pooled figure; the declaration keeps a deliberate pooled analysis possible
  (clarification).
- Alternatives: always refuse mixing (rejected: blocks a declared "with" figure that research may want).

## `--json` lists

- Decision: `--json` adds `answered_after_safety_stop_cells` and `safety_stop_unknown_cells` (cell numbers in file order) inside
  `groups`; without `--json` only the counts (research via the lead).
