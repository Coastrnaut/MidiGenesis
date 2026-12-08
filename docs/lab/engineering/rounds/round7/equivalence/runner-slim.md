# run_experiment.py and studio.py slimming: equivalence log (MG-963)

Status: in-progress. Step 1a (the command forms forward to mg_evidence) was written and tried on 2026-12-08 (commit
088a346bd) and then reverted on this branch because two tests fail with it (below); run_experiment.py is byte-identical
to 23a10f5ba again. Step 1b (removal of the moved names with their importers) and part 2 (studio.py) are not started.

## Findings of the step 1a trial (2026-12-08, slot Release build)

- A development dry run of E02 through the forwarding runner (`run_experiment.py E02 --dry-run --dev-bin DIR`) ends
  with exit 0 and a complete run folder (result.json, manifest.json, attempts.jsonl, raw tables, recorded calls).
- `governance.r6_deviation_planted` and `governance.r6_deviation_report` pass with `deviations` and
  `deviation-summary` forwarded to mg_evidence (2/2).
- `governance.r6_runner_bin_root` fails (7 of 8 `^governance\.r6_runner` tests pass): in the "matching tree" case (a
  registered run on a planted, committed git root, default output folder inside that root) `mg_evidence run` ends
  `not_run: dirty_tree`, where the Python runner read the tree state before writing anything and gave `support`. A
  real behaviour difference of `mg_evidence run` (MG-951), not covered by evidence.r7_run_entry; proposed fix: read
  the git state before creating the run folder or `.mg-run`, as the Python runner did (new chore or MG id; owner of
  tools/evidence run). Until then the forwarding cannot land.
- `evidence.r7_run_entry` fails by construction: it compares `mg_evidence run` against the head run_experiment.py as
  the oracle (tests/r6/r7/run_entry_check.py RUNNER); once the head forwards, the oracle must come from the
  `evidence.r7_oracle_runner` export (spec clarification 2026-12-08, task T015). That conversion belongs with step 1a.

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
