# Contract: alias arms, resolved model and boundaries (MG-3909)

## Arm validation (`factory plan|run|rerun|ask|interleave`)

- `route: cli`, `model` ∈ {full `claude-…` id, `opus`, `sonnet`, `haiku`}; anything else: `factory.arm`
  ("a cli arm's model is a full claude- id or the alias opus, sonnet or haiku").
- Alias arm: the pinned arm carries `"model_alias": "<alias>"`; the label and the plan sha256 therefore differ from a
  fixed-id arm. Fixed-id arms: pinned arm, label and plan bytes unchanged.
- `factory plan` / `--dry-run` print, for alias arms only, one extra line after the label:
  `model: alias: opus (the CLI resolves it at send time; each cell records the model that answered)`.

## Command line

- `--model opus` is passed unchanged. `buildCliArgs` accepts the three aliases only with `allowModelAlias`; without it,
  and for every other non-id, `cli.model_invalid` and nothing starts.

## Per-cell checks (stream)

- Alias arm: init model must start with `claude-<alias>-`; every assistant message model must equal the init model;
  else `cli.model_swap` (the cell fails, nothing is resent).

## Run folder

- `model-resolved.json` (data-model.md). First non-empty answer sets `model`.
- A replied/held/refused cell answered by another model: record gains `model_boundary {from,to}`; one pending boundary
  per new `to`; the run stops starting cells: run state `paused`, code `factory.model.resolved_changed`, exit 4, event
  `model_boundary`.
- While a boundary is pending, the gate refuses every start with `factory.model.resolved_changed` ("the CLI now answers
  with <to>, not <from>; read the cells and approve again with factory consent; nothing was sent").
- `factory consent --run DIR --plan-sha256 SHA`: when boundaries are pending, marks them accepted, sets `model` to the
  newest `to`, writes `model_boundaries_accepted` into consent.json and prints
  `model boundary accepted: <from> -> <to> at cell N`. Without pending boundaries: unchanged bytes and output.
- Nothing is resent: the flagged cells stay as answered; `factory rerun` is the only way to send a cell again.
