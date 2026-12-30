# Research: MG-5366

## R1. What happens today

- **Decision**: refuse before the journal is opened.
- **Rationale**: read in `runall.cpp`: only a `--bin-root` resume passes the shared preflight. A `--dev-bin` resume reads
  plan.json, then `Journal` may rewrite a torn journal, leftovers (`.tmp`) are removed, `selfcheck-probe.json` is
  written, the folder of each entry that isn't reused is removed, and summary.json gets `"mode": "dev"`. The journal's
  input hashes hold the registry and the plan, not the build, so nothing else notices the change of programs.
- **Alternatives considered**: keep the old entry folder under another name and go on. Refused: the summary would still
  mix two kinds of results.

## R2. Where the kind is written

- **Decision**: field `mode` in the journal record `start plan`, the first record of every new run.
- **Rationale**: the journal is made before anything else and is read on every resume. Its checksum covers all fields of
  a record, and the readers look only for `stage`, `event`, `seq` and the hashes, so old and new readers take the record.
  The bundle keeps the journal in its environment part, outside the content root.
- **Alternatives considered**: a field in plan.json: changes the plan's hash, so every older stopped run would run again.
  A file of its own: needs a place in the self-check's list of known files and in the bundle's.

## R3. Marks in older folders

- **Decision**: `registered` counts wherever it stands: summary.json, selfcheck.json, and `result.json`, `manifest.json`
  and `.mg-run/state.json` of an entry. Development is shown by `dev` in summary.json and by `dry` in an entry's files.
  `dev` in selfcheck.json doesn't count as proof.
- **Rationale**: `mg_evidence run --dev-bin` writes `dry`, not `dev` (run.cpp). The command `selfcheck` can be run later
  with development programs on a registered folder and then writes `dev` into selfcheck.json.

## R4. Unknown kind

- **Decision**: refuse when the journal is silent and an entry folder with files, or a summary, doesn't say development.
  In an entry each of result.json, manifest.json and state.json that is there must say it.
- **Rationale**: the same rule as MG-5356: no mark is a real run until shown otherwise, and a file that can't be read is
  no mark. Cost: an older development run
  whose entry left only a `runner.log` can't be resumed; the operator starts a new folder.

## R5. Not covered, reported

- A `--bin-root` resume of a development folder keeps finished development entries in a summary that says registered. The
  shared preflight checks the journal's records, not their kind.
