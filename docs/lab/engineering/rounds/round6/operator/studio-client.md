# Python studio client and experiment scaffold (MG-752, R6-196)

Research scripts call the studio through one standard-library client in `scripts/experiments/studio.py` (run with
`python -I`). The client shares the operator wrapper's argv templates, transcript and diagnostic codes
([op-cli.md](op-cli.md)), so each call is recorded once and can be replayed agent-free ([replay.md](replay.md)).

## Client

```python
import os, sys
sys.path.insert(0, "<repo>/scripts/experiments")   # python -I leaves it off sys.path
from studio import Client, StudioError, api
c = Client(session="my-run", bin="<folder of midigenesis_ws>")   # out/r6-operator/my-run/
r = api.analyze(c, input="song.mgl", all=True, clock="2026-01-01T00:00:00Z", seed=7)
r.envelope, r.exit, r.revision, r.content_hash   # the mg.studio.cli/1 envelope
```

- `api` is a generated block (between `# BEGIN generated studio api` and `# END generated studio api`): one static
  function per catalogued command, named after the command id (`lock add` -> `api.lock_add`). Keyword arguments are the
  command's parameters (`from` is `from_`) and the host options (`input`, `project`, `score`, `clock`, `seed`,
  `base_revision`, `dry_run`); positional words follow the client. Regenerate it, with every other studio catalog,
  through the goldens front end after the command table changes: `cmake -DCLASS=catalogs "-DREASON=TEXT"
  [-DBUILD_DIR=DIR] -P cmake/goldens_update.cmake` (C7; it also writes the command catalog page and the studio action
  audit). `python -I scripts/experiments/studio.py client-api write --bin DIR` writes the block alone; `client-api
  check` exits 1 while it differs (CTest `governance.r6_studio_client_catalog`).
- Before any program starts, a call is checked against the live catalog (`studio --help --json`): an unknown command
  (`op.usage.unknown_request`), a parameter outside the closed schema, a bad value or a missing required parameter
  (`op.validation.params`, field named) give `StudioError` with the catalog's invalid-parameter exit (2); a provider
  other than `offline`, `mock`, `mock:<script>` or `replay:<transcript>` gives `op.validation.provider` (exit 7); a
  credential-like argument gives `op.validation.secret_like` (exit 5). Each refusal is one `rejected` record.
- An accepted call is a `studio` child record with a `client` object: `command_id`, `args_sha256` (canonical command,
  words and parameters), `envelope_sha256` (canonical envelope) and `revision_content_hash`. A call whose exit is not
  in `expect` (default 0) raises `StudioError` with the studio exit and diagnostic code. No call is retried or resent.
- `children.log` in the session folder lists every program start the client made; a start without a client record is
  an unrecorded call (counted by `cli.r6_operator_authored_replay`).

## New experiments

| Step | Command | Result |
|---|---|---|
| Scaffold | `studio.py op new-experiment <name> [--root DIR]` | `docs/lab/experiments/<name>/`: prereg.md (23 empty fields), run.py, fixtures.json, results/ |
| Freeze | `studio.py op freeze <name> [--root DIR]` | prereg.lock.json (`mg.r6.experiment.lock/1`) or exit 7 `op.freeze.field_missing`, `op.freeze.cost_not_offline`, `op.freeze.fixture_hash`, `op.freeze.frozen` |
| Run | `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md [--bin DIR]` | results/run.json (`mg.r6.experiment.run/1`) or exit 7 `freeze_mismatch` / `fixture_mismatch` |

The reproducibility lint of `op freeze` scans run.py and the experiment-folder modules it imports (AST, no execution)
and records findings `{rule, file, line}`; it never refuses (owner decision 2026-12-03). Rules: `unseeded-random`
(a `random` module call with no `random.seed(...)` in the file, or `random.Random()` without a seed), `wall-clock`
(`time.time`, `time.time_ns`, `datetime.now`, `datetime.utcnow`, `date.today`), `unlisted-read` (`open(...)` or
`Path(...)` of a literal path outside the experiment folder that fixtures.json does not list), `subprocess-or-socket`
(imports of subprocess, socket, urllib, http, ftplib, smtplib or requests; `os.system`, `os.popen`), `hash-order`
(iterating a set, `hash(...)`). Limits: names imported with `from random import ...` and paths built at run time are
not seen. The project skill `.claude/skills/r6-new-experiment/SKILL.md` walks a session through the steps.

## Tests

`ctest --preset windows-msvc-release -R "^(governance\.r6_studio_client_catalog|governance\.r6_studio_client_schema|governance\.r6_experiment_scaffold|governance\.r6_experiment_freeze|governance\.r6_experiment_script_lint|cli\.r6_studio_client_smoke|cli\.r6_operator_authored_replay|cli\.r6_studio_client_cli_parity)$"`
(drivers under tests/r6/operator/{client,scaffold,driver}/). The parity check runs every catalog example and five
refusal cases both ways; an envelope that also differs between two direct CLI runs is listed as product
non-determinism (today: `studio export --format archive`), not a parity failure.
