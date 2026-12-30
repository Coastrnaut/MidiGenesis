# Research: A dry run refuses an output folder that holds a real run

All facts are from reading the code at b8f8474f4c.

## R1. How `mg_evidence run` recognises a registered run

- **Decision**: `result.json`, `manifest.json` and `.mg-run/state.json` each carry `mode`. Any of them that isn't `dry` refuses. If none exists but
  `attempts.jsonl`, `deviations.md` or `result.md` has content, the kind is unknown and it refuses too.
- **Rationale**: every dry run writes `mode: dry` into all three; a run stopped halfway keeps its state file. A dry run now writes the
  state file first, so one that stops in its checks is known too. A dry-run folder left that way by an older version is refused once.
- **Alternatives**: refusing every folder with a result, as a registered run does. Rejected: `out/r6-dry/E-nn` is reused by design.

## R2. How `real_validation` recognises a practice record

- **Decision**: `mock: true` in `result.json`, `summary.json`, `stages.json`, `preflight.json` and in the first row of `cells.jsonl`; the mark file beside a song
  project. Request logs have no mark: they count as practice only beside a marked record.
- **Rationale**: the same marks and the same default (no mark is real) as MG-4538.
- **Alternatives**: refusing practice folders for practice dry runs. Rejected: it protects nothing real.

## R3. How production's plan is told apart from a run

- **Decision**: a dry run writes `dry_run: true` into `preflight.json`. A real run writes the same file without it. The older mark of MG-5229
  (`recorded_amounts: not_read`) still counts.
- **Rationale**: both kinds of run write this file, and a dry run without a share had no mark.
- **Alternatives**: another file name for dry runs. Rejected: tests and readers know this one.

## R4. Where the check sits in `real_validation`

- **Decision**: first of all checks, before the backend check, the practice check and the authorization check. It needs only the arguments.
- **Rationale**: a refused backend writes `cli-preflight-refused.json` into the folder, a refused authorization `authorization-refused.json`.
- **Alternatives**: where MG-5229 put it, after the share is read. Rejected: the folder wouldn't stay unchanged.

## R5. `brief.json` and `dry-run.json`

- **Decision**: neither counts as a record. **Rationale**: a dry run writes both.

## R5a. The second folder and the key check (reader's F2 and F3, lead ruling 562)

- **Decision**: `--evidence-dir` gets the same check as `--out`, before anything is written. With `--preflight yes` beside `--dry-run yes` any record refuses.
- **Rationale**: the copy replaces the five files in that folder; the key check always writes `result.json`, whatever was there.
- **Alternatives**: another file name for the result of the key check. Rejected: its readers know this one, and a key check alone keeps its behaviour.
- **Limit**: of the row files (`cells.jsonl`, `cli-cells.jsonl`, `cli-usage.jsonl`) the first row decides. MG-4538 keeps `bench` from mixing practice and real rows.

## R6. Commands left alone

`factory`, `kit run`, `run-all --dry-run`, `ne6 run --dry-run` and `studio ... --dry-run` write nothing into a used folder or refuse it. A factory dry run
over a planned folder is how a person reads the plan's hash, so it must go on working.
