# Operator wrapper: `python -I scripts/experiments/studio.py op` (MG-729, R6-182)

The operator wrapper is a convenience entry point for recorded runs. It is not a capability gate: everything it does
can also be done by calling the studio CLI and the experiment runner directly. Its value is that every process it
starts comes from one table of argv templates and is appended to the session transcript. The operator guide
(operator-contract.md, MG-693) calls it `op.py <verb>`; that is this same entry point (there is no separate op.py file).

```
python -I scripts/experiments/studio.py op <verb> --session NAME [--sessions DIR] [--root DIR] ...
```

- `--session NAME`: 1-64 letters, digits, `.`, `_` or `-` (anything else exits 5 naming `session`).
- `--sessions DIR`: the parent folder of the sessions; default `out/r6-operator` under the repository root.
- `--root DIR`: the tree the runner reads (default the repository; the tests pass the runner's planted root).
- stdout carries one JSON document `{"schema": "mg.r6.operator/0", "verb": ..., "ok": true, "result": {...}}` or
  `{..., "ok": false, "error": {"code": ..., "message": ...}}`; diagnostics go to stderr.

## Verbs

| Verb | Arguments | What it does | Exit codes |
|---|---|---|---|
| `plan` | `<entry> --dev-bin DIR` | Creates the session, runs the runner's dry run for the entry, writes plan.json and prints the plan: per step the argv, `expected_exit` (the exit the dry run observed), program and configuration, plus the version source commit of each binary. The header records `plan_sha256`, the sha256 of the printed plan (canonical JSON). A failing dry run gives outcome `step_unexpected_exit` with step `runner`. | 0; 2 no entry or no `--dev-bin`; 7 the session exists (a plan is fixed once written) |
| `run` | `[--bin-root DIR]` | Runs the runner once for the planned entry: registered with `--bin-root`, else the planned dry run. Checks every studio call the runner made against the plan's expected exits. Outcome `completed`, or `step_unexpected_exit` naming the step (`runner` or the call's step index). Never retries. | 0; 3 no session; 7 no plan |
| `studio` | `<words> [--<param> value]... [--input\|--project\|--score FILE] [--clock T] [--seed N] [--bin DIR] [--program NAME] [--expect CODE]...` | Checks the words and parameters against the session's catalog, then runs one studio command. The first call of a new session needs `--bin` and fetches the catalog (template `catalog`) and the build identity (template `version`); the binary is `midigenesis_ws` when present, else `midigenesis_studio_core`. Outcome `completed` when the exit is in `--expect` (default 0), else `step_unexpected_exit` with the record's sequence number. | 0; 2 unknown command or option; 3 no binary; 5 invalid parameter, `field <name>` named |
| `status` | | Session name, entry, record and child counts, whether a plan exists, the last outcome. | 0; 3 no session |
| `verify` | | Checks the transcript structure: header first, contiguous sequence numbers, known kinds, template ids and outcomes, required fields. Outcome `verified` or `chain_broken` with the first bad record. The hash chain is MG-737. | 0; 3 no session |
| `replay` | `[--bin DIR] [--cross-build]` | Re-runs every recorded child (except build identity and earlier replays) in a fresh copy of the session scratch folder and compares exit codes, and for `studio` and `catalog` children the stdout sha256. Outcome `replayed` or `replay_mismatch` with the first differing record. Agent-free replay of whole experiments is MG-740. | 0; 3 no session; 7 the binaries differ from the recorded build without `--cross-build` (a cross-build replay compares exit codes only) |
| `report` | | The recorded plan sha256, build identity, children (template, exit, stdout sha256), verdicts and the sha256 and outcome of the runner's result.json, unchanged. | 0; 3 no session |

The verbs for new experiments (scaffold and freeze) and the typed client are MG-752.

## Templates

Every child starts from one of these argv templates, with an argv list (no shell), CREATE_NO_WINDOW and below-normal
priority on Windows, the session scratch folder as working directory, and the Qt bin folder of the binary folder's
build tree (its CMakeCache `Qt6_DIR`) first on PATH. Children run one at a time (the plan allows at most 4), each with
a 900 s bound, and a failed child is never retried or resent.

| Template | argv |
|---|---|
| `catalog` | `{bin}/<program> studio --help --json` |
| `version` | `{bin}/<program> --version --json` |
| `studio` | `{bin}/<program> studio <words> <options> --json` |
| `runner-dry-run` | `{python} -I {repo}/scripts/experiments/run_experiment.py <entry> --dry-run --dev-bin {bin} --out {scratch}/plan --root {root}` |
| `runner` | `{python} -I {repo}/scripts/experiments/run_experiment.py <entry> (--bin-root DIR \| --dry-run --dev-bin {bin}) --out {scratch}/run --root {root}` |

Recorded argv keep the anchors `{scratch}`, `{bin}`, `{sessions}`, `{root}`, `{repo}`, `{home}` (checked in that
order; `{home}` catches any other path under the user's home folder) and `{python}` in place of the local folders, so
a transcript holds no home paths; session.json (local, not a record) keeps the real paths. A child is started with
exactly the argv a replay rebuilds from its record (anchors expanded, forward slashes).

## Session folder and transcript

`<sessions>/<session>/`: transcript.jsonl (the record), session.json (local paths), plan.json, catalog.json, scratch/,
replay-scratch/. transcript.jsonl has one canonical JSON object per line (sorted keys), schema
`mg.r6.operator.transcript/0`:

| Kind | Fields |
|---|---|
| `header` | `seq` (1), `schema`, `session`, `wrapper_version`, `entry` (or null), `plan_sha256` (or null), `build` (per program: `version_sha256`, `source_commit`) |
| `child` | `seq`, `verb`, `template`, `argv` (anchored), `cwd` (anchored), `exit` (null on timeout), `stdout_sha256`, `stdout_bytes`, `stderr_sha256`, `stderr_bytes` |
| `verdict` | `seq`, `verb`, `outcome`, `step` (null, `runner`, a step index or a record sequence number) |

The children a verb starts are appended after they end; a session's first records (catalog, build identity, dry run)
follow the header. Hash chaining, redaction and per-file hashes are MG-737.

## Exit codes

One table (`EXIT` in studio.py), the R6-061 codes with the same keys as the studio catalog's `exit_codes`:

| Code | Key | Used for |
|---|---|---|
| 0 | ok | success, including negative verdicts in `result.outcome` |
| 1 | internal | a bug in the wrapper |
| 2 | usage | unknown verb, option, command words or entry argument; missing `--session`, `--bin` or `--dev-bin` |
| 3 | io | unknown session, missing binary, unreadable catalog |
| 5 | validation | a parameter fails the catalog schema (`field <name>`), an invalid session name |
| 7 | refused | `plan` on an existing session, `run` without a plan, `replay` on another build without `--cross-build` |

## Outcomes

`completed`, `step_unexpected_exit`, `verified`, `chain_broken`, `replayed`, `replay_mismatch`. A negative outcome is
exit 0; the operator guide's stop rule applies to it.

## Offline and no guard

No verb records consent, raises a budget, selects a provider or opens a network connection; the wrapper starts only
the local binaries and the runner. It checks arguments for convenience; the studio CLI and the runner keep every
check of their own.

## Tests

`governance.r6_operator_wrapper_table` (these tables equal VERBS and TEMPLATES), `governance.r6_operator_wrapper_schema`
(refused requests start no process), `governance.r6_operator_exit_codes` (EXIT against the catalog, no literal exit
code), `cli.r6_operator_wrapper_smoke` (the runner's planted entry E93 through plan and run, `studio info` through
`midigenesis_ws`, the session verbs and tampered copies). Sources in tests/r6/operator/wrapper/.
