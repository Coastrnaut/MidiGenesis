# Contract: the dialect of a planned run (MG-4210)

## Commands

- `factory plan ... --dialect D` on a new folder: writes `"dialect": "D"` into `run.json` and prints the line `dialect D` after the line
  `plan sha256 ...`. `factory plan` on this folder later prints the same line and the same hash.
- `factory run`, `factory rerun` and a detached start take `D` from the plan when `--dialect` is missing.
- `--dialect` with a brief pool is refused as before (`cli.usage`).

## Refusal `factory.dialect_changed` (exit code 2, like the other refusals of a plan)

- Another dialect: `this run was planned and approved with the dialect funk, not industrial; leave --dialect out or plan a new folder; nothing was
  written or sent`
- `factory plan --dialect` on a plan without one: `the plan in this folder names no dialect; give --dialect at factory run or plan a new folder;
  nothing was written or sent`

- Another dialect than an earlier run of a plan without one: `an earlier run of this folder read its songs in the dialect funk, not industrial; leave
  --dialect out or plan a new folder; nothing was written or sent`

## `dialect.json` in the run folder

Only when the plan names no dialect and a run was given one: `{"schema": "mg.factory.run_dialect/1", "dialect": "funk", "kept_at_utc": "..."}`. Written once,
before the first song of that run. When it is missing, `label.dialect` of `envelope.json` counts if it is funk, industrial or mixed. When it can't be read:
`factory.dialect_unreadable`, exit code 2: `dialect.json in the run folder names no dialect that can be read; it keeps the dialect of the earlier runs. Put it
back or plan a new folder; nothing was sent`

## Held cut without a dialect

`the replies meet inside line N: <the text around the cut, as before>; no dialect was given to read the cut against (funk, industrial or mixed); give --dialect at the next factory run or factory rerun, for the songs sent from then on`

State `held`, code `factory.seam_unresolved`, as before.
