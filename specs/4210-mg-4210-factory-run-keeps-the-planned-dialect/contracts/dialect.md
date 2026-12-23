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

## Held cut without a dialect

`the replies meet inside line N: <the text around the cut, as before>; no dialect was given to read the cut against (funk, industrial or mixed)`

State `held`, code `factory.seam_unresolved`, as before.
