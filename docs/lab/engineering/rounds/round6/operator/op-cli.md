# Operator wrapper: `python -I scripts/experiments/studio.py op` (MG-729, R6-182; transcript version 1 MG-737, R6-184)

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
| `plan` | `<entry> --dev-bin DIR [--clock T]` | Creates the session, runs the runner's dry run for the entry, writes plan.json and prints the plan: per step the argv, `expected_exit` (the exit the dry run observed), program and configuration, plus the version source commit of each binary. The header records `plan_sha256`, the sha256 of the printed plan (canonical JSON). A failing dry run gives outcome `step_unexpected_exit` with step `runner`. MG-892: `--clock T` (a UTC time `YYYY-MM-DDTHH:MM:SSZ` or `YYYY-MM-DDTHH:MM:SS.mmmZ`, the studio host's format) is passed to the runner's dry run, so its wall-clock fields (manifest.json `started_utc`/`ended_utc`, deviations.md) equal T, and the plan's `runner_argv` carries it; it is checked before the session is created. | 0; 2 no entry or no `--dev-bin`; 5 invalid `--clock` (`op.validation.clock`, `field clock`); 7 the session exists (a plan is fixed once written) |
| `run` | `[--bin-root DIR] [--clock T]` | Runs the runner once for the planned entry: registered with `--bin-root`, else the planned dry run. Checks every studio call the runner made against the plan's expected exits. Outcome `completed`, or `step_unexpected_exit` naming the step (`runner` or the call's step index). Never retries. MG-892: `--clock T` (same format) is passed to the runner, so its wall-clock fields equal T; `run` uses only its own `--clock`, never the plan's (without it nothing is passed, as before). It is checked before any child starts. | 0; 3 no session; 5 invalid `--clock` (`op.validation.clock`, `field clock`); 7 no plan |
| `studio` | `<words> [--<param> value]... [--input\|--project\|--score FILE] [--clock T] [--seed N] [--bin DIR] [--program NAME] [--expect CODE]...` | Checks the words and parameters against the session's catalog, then runs one studio command. `--dry-run` is a host option; positional words after the command fill the first unset required string parameter, else `args`, else the parameter whose enum holds the word (MG-752). The first call of a new session needs `--bin` and fetches the catalog (template `catalog`) and the build identity (template `version`); the binary is `midigenesis_ws` when present, else `midigenesis_studio_core`. Outcome `completed` when the exit is in `--expect` (default 0), else `step_unexpected_exit` with the record's sequence number. | 0; 2 unknown command or option; 3 no binary; 5 invalid parameter, `field <name>` named |
| `status` | | Session name, entry, record and child counts, whether a plan exists, the last outcome. | 0; 3 no session |
| `verify` | `[--chain] [--schema]` | Version 1 (MG-737): checks every record's sequence number, canonical form, own `sha256`, `prev_sha256` link and schema (operator/schema/transcript.schema.json), then the head in chain-head.txt. Outcome `verified` (`records`, `head`), `chain_broken` with the first failing record and an `op.chain.*` reason, or `schema_invalid` with the record, an `op.schema.*` reason and the field. A version 0 (MG-729) transcript gets the structure check without flags and `chain_broken` `op.chain.unchained` at record 1 with `--chain` or `--schema`. | 0; 3 no session |
| `replay` | `[--bin DIR] [--fresh DIR] [--cross-build]`; alias `studio.py replay <session>/transcript.jsonl [options]` | MG-740 agent-free replay ([replay.md](replay.md)): verifies the chain, checks the build identity (source commit, preset, compiler, build type), rebuilds a fresh scratch from the recorded operator-placed inputs, re-runs every recorded child once through its template and compares exit, stdout sha256, envelope revision and content hash, output files and runner result (only the frozen volatile list in scripts/experiments/studio_volatile.json may differ); re-validates recorded rejections; checks `studio run` transcripts with `studio replay`; refuses steps naming a provider other than offline, `mock:` or `replay:`. Report `mg.r6.operator.replay/1` in `<fresh>/replay-report.json`; outcome `replayed` or `replay_mismatch` with the first mismatching record. | 0; 3 no session; 7 `op.replay.unverified`, `op.replay.build_mismatch` (without `--cross-build`), `op.replay.fresh_not_empty` |
| `report` | | The recorded plan sha256, build identity, children (template, exit, stdout sha256), verdicts and the sha256 and outcome of the runner's result.json, unchanged. | 0; 3 no session |
| `new-experiment` | `<name> [--root DIR]` | MG-752: creates `docs/lab/experiments/<name>/` below the root (default: this worktree) with `prereg.md` (the 23 `- **Field**: ` lines of the experiments-r6.md entry form, empty), `run.py` (a client template; it puts scripts/experiments on `sys.path`, or `MG_EXPERIMENTS` when set), `fixtures.json` (`{"fixtures": []}`, each item `path` relative to the root and `sha256`) and `results/`. No session, no child. | 0; 7 `op.scaffold.name` (not `[a-z0-9-]`, or the folder exists; nothing written) |
| `freeze` | `<name> [--root DIR]` | MG-752: refuses an empty or missing field, a cost class other than `offline` or a fixture whose sha256 differs; then runs the reproducibility lint over run.py and the experiment-folder modules it imports (rules `unseeded-random`, `wall-clock`, `unlisted-read`, `subprocess-or-socket`, `hash-order`; findings are recorded, never refused) and writes `prereg.lock.json` (`mg.r6.experiment.lock/1`: the sha256 of prereg.md, run.py and fixtures.json and the findings). The runner's `--entry docs/lab/experiments/<name>/prereg.md` refuses a changed frozen file. | 0; 3 no experiment; 7 `op.freeze.field_missing`, `op.freeze.cost_not_offline`, `op.freeze.fixture_hash`, `op.freeze.frozen` |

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
| `runner-dry-run` | `{python} -I {repo}/scripts/experiments/run_experiment.py <entry> --dry-run --dev-bin {bin} --out {scratch}/plan --root {root} [--clock T]` |
| `runner` | `{python} -I {repo}/scripts/experiments/run_experiment.py <entry> (--bin-root DIR \| --dry-run --dev-bin {bin}) --out {scratch}/run --root {root} [--clock T]` |

Recorded argv keep the anchors `{scratch}`, `{bin}`, `{sessions}`, `{root}`, `{repo}`, `{home}` (checked in that
order; `{home}` catches any other path under the user's home folder) and `{python}` in place of the local folders, so
a transcript holds no home paths; session.json (local, not a record) keeps the real paths. A child is started with
exactly the argv a replay rebuilds from its record (anchors expanded, forward slashes).

## Session folder and transcript

`<sessions>/<session>/`: transcript.jsonl (the record), chain-head.txt (the last record's `sha256`), session.json (local
paths), plan.json, catalog.json, scratch/, replay-scratch/, and the MG-740 local sidecars (not chained): blobs/ (kept stdout and output files by sha256; none that holds a key-shaped value, MG-5348), inputs.jsonl (operator-placed scratch inputs), scratch-state.json, rejected.jsonl (anchored argv of non-secret rejected requests) and replay-check/. transcript.jsonl has one canonical JSON object per line
(sorted keys, separators `,` and `:`, UTF-8, LF), schema `mg.r6.operator.transcript/1` (MG-737, R6-184), validated by
[schema/transcript.schema.json](schema/transcript.schema.json):

| Kind | Fields (besides `kind`, `seq`, `prev_sha256`, `sha256`) |
|---|---|
| `header` | `schema`, `session`, `wrapper_version`, `entry` (or null), `plan_sha256` (or null), `operator_guide_sha256` (operator-contract.md), `skills` (path and sha256 of each `.claude/skills/r6-*/SKILL.md` in use; empty while none exist), `build` (per program: `version_sha256`, `source_commit` (as the build reports it: a commit id, or a commit id with the suffix `-dirty` when the build was configured on a tree with uncommitted changes; null when the commit is unknown), `source_dirty` (MG-888: true for a `-dirty` commit, false for a plain commit id, null when the commit is unknown; never defaulted to false; transcripts recorded before MG-888 lack it and still verify), `build_type`, `compiler`, `preset` (the configure preset whose binaryDir holds the binary folder, or null), `binary_sha256_info` (information only: MSVC binaries embed paths and link times)) |
| `child` | `verb`, `template`, `argv` (anchored), `cwd` (anchored), `env_sha256` (sha256 of the canonical object of what the wrapper set in the child's environment, anchored), `exit` (null on timeout), `stdout_sha256`, `stdout_bytes`, `stderr_sha256`, `stderr_bytes`, `files` (files new or changed below the working folder: relative `path`, `sha256`, `bytes`), `envelope_revision` and `envelope_content_hash` (a studio envelope's `revision` and `content_hash`, else null), `runner_result_sha256` (the runner's result.json, else null); `client` (MG-752, only on a call made through the Python studio client: `command_id`, `args_sha256` (canonical command, words and parameters), `envelope_sha256` (canonical envelope, else null), `revision_content_hash`) |
| `rejected` | `verb`, `code` (the fixed diagnostic code), `arg_index` (the position of a secret-like argument, else null) |
| `verdict` | `verb`, `outcome`, `step` (null, `runner`, a step index or a record sequence number) |

**Hash chain.** `sha256` is the sha256 of the record's canonical JSON without `sha256`; `prev_sha256` is the previous
record's `sha256` (64 zeros for the header); chain-head.txt is rewritten after every append. Deleting, inserting,
reordering or editing a record, truncating the file or appending a record breaks `op verify` at that record or at the
head. The chain is integrity evidence, not a signature (no key: the operator must not hold one); a full rewrite of the
file and the head forges it, so copy the head into the result manifest or a commit where stronger anchoring matters.
Replay does not refuse a broken chain; `op verify` reports it.

**No free text.** Every string field is a hash, an anchored path or argv element, an id, a fixed diagnostic code, an
enum value or a version string, each bounded by a pattern, enum or const in the schema. No model output, prompt,
chat text, credential or error message is recorded (messages go to stderr only). Studio script transcripts (R6-070)
written by a step appear only as a `files` hash of that step.

**Redaction.** Before any verb runs, every argument is screened: `sk-ant-` prefixes, `sk-` followed by 20 or more key
characters, `Bearer` tokens, `AKIA` access key ids, the value of an option whose name ends in `key` (so also `api-key`,
`access-key`, `secret-key`), `token`, `password` or `secret`, and runs of 40 or more `[A-Za-z0-9+=_-]` characters mixing upper case,
lower case and digits that are not 40- or 64-digit hex. A match exits 5 with `op.validation.secret_like`, naming only
the argument position; nothing is started, and on an existing session one `rejected` record (code and position) is
added. This is redaction, not access control: false refusals are acceptable, recording a secret is not.

**Rejected requests.** Any refusal on an existing session (unknown command, schema-invalid parameter, plan on an
existing session, ...) appends a `rejected` record with its code; a refusal before the session exists records nothing.

## Exit codes

One table (`EXIT` in studio.py), the R6-061 codes with the same keys as the studio catalog's `exit_codes`:

| Code | Key | Used for |
|---|---|---|
| 0 | ok | success, including negative verdicts in `result.outcome` |
| 1 | internal | a bug in the wrapper |
| 2 | usage | unknown verb, option, command words or entry argument; missing `--session`, `--bin` or `--dev-bin` |
| 3 | io | unknown session, missing binary, unreadable catalog |
| 5 | validation | a parameter fails the catalog schema (`field <name>`), an invalid session name, a secret-like argument (`op.validation.secret_like`), an invalid `--clock` on `plan` or `run` (`op.validation.clock`, MG-892) |
| 7 | refused | `plan` on an existing session, `run` without a plan, `replay` on an unverified chain, on another build without `--cross-build` or into a non-empty `--fresh` folder |

## Outcomes

`completed`, `step_unexpected_exit`, `verified`, `chain_broken`, `schema_invalid`, `replayed`, `replay_mismatch`. A negative outcome is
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
