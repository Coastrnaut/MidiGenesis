# run_experiment.py and studio.py slimming: equivalence log (MG-963)

Status: in-progress (step 1a written: the command forms forward to mg_evidence; step 1b, the removal of the moved
names with their importers, and part 2, studio.py, are not started).

- Old revision: 23a10f5ba8ec7addeca1dad2179ce9da08afff64 (tests/r6/runner/slim/old_rev.txt), main before MG-963; the
  old side of every comparison is `mg_evidence equiv export --old-rev` of that revision.
- Removal gate: MG-962's `Removal gate:` line (equivalence-report.md). This step removes no name.
- Inputs: development dry runs (`--dry-run --dev-bin`), synthetic and planted cases only; never `--bin-root` in a test,
  never registered inputs, the holdout, its backup or the sealed briefs.

## Command forms (FR-001, row O9)

| Form | Before (23a10f5ba) | After (step 1a) |
|---|---|---|
| `run_experiment.py Exx [--bin-root DIR\|--dev-bin DIR] [--dry-run] [--mock] [--use-fallback] [--seeds L] [--out DIR] [--evidence-dir DIR] [--root DIR] [--clock T]` | Python `Run.execute` | `mg_evidence run --entry Exx ... --root <repo> --python <this interpreter> --runner run_experiment.py` |
| `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR]` | Python `entry_main` | `mg_evidence run --entry <prereg> ...` |
| `run_experiment.py deviations RUN_DIR [--write] [--root DIR]` | Python `deviation_main` | `mg_evidence deviations ...` (tools/evidence/runner_commands.cpp:188) |
| `run_experiment.py deviation-summary RUN_DIR... [--out FILE] [--root DIR]` | Python `deviation_main` | `mg_evidence deviation-summary ...` (runner_commands.cpp:214) |
| `run_experiment.py analysis-step --state FILE` | Python | unchanged (started by `mg_evidence run`) |
| `run_experiment.py -h` | argparse usage, exit 0 | the module docstring, exit 0 |

The entry id may stand anywhere among the options, as with the old argparse form; `e02` is upper-cased as before.
`--root` defaults to this file's repository, as before. The forms pass stdout, stderr and the exit code through
unchanged.

mg_evidence location: `--evidence-bin DIR`, else `MG_EVIDENCE` (a file or a folder), else the `--dev-bin` folder, the
`--bin-root/<configuration>` folders or the `--bin` folder, else the repository build trees
(build/<preset>/Release); absent: exit 3, `error: mg_evidence not found (looked in: <list>)` on stderr.

## Condition 10 (keys the wrappers read)

The step 1a wrappers read no key: stdout, stderr and the exit code pass through unparsed. (The Context methods, step 1b,
keep reading the step answers as ForwardingContext does today.)

## Condition 5 (raises)

Step 1a removes no raise: `Refusal`, `RecordedRefusal` and the preflight refusals were already raised by `mg_evidence
run` for the forwarded path since MG-951 (row O3); the forms now reach only that path.

## 5.3 code-identity fields

None added by step 1a. The manifest `scripts_r6_sha256` and runner-run.json `command` were declared by MG-907 and
MG-952.

## Timings (SC-006)

To be logged by `research.r7_runner_slim` (step 1b).
