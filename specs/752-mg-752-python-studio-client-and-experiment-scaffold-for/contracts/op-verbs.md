# Contract: client API and new verbs (MG-752)

- `python -I scripts/experiments/studio.py op new-experiment <name> [--root DIR]` -> creates the folder; exit 0; refuses an invalid or existing name (exit 7, `op.scaffold.name`).
- `python -I scripts/experiments/studio.py op freeze <name> [--root DIR]` -> exit 0 with `prereg.lock.json`; exit 7 with `op.freeze.field_missing` (field), `op.freeze.cost_not_offline`, `op.freeze.fixture_hash` (path).
- `python -I scripts/experiments/studio.py client-api write|check` -> regenerate / compare the generated block (exit 0 equal, 1 differs).
- `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md ...` -> refuses `freeze_mismatch` when a locked file changed.
- Python: `from studio import Client, StudioError`; `c = Client(session=..., provider="mock:...")`; `api.<command>(c, **params) -> Result(envelope, exit, revision_content_hash)`; `StudioError.exit`, `.code`, `.field`.
- CTest names: governance.r6_studio_client_catalog, governance.r6_studio_client_schema, governance.r6_experiment_scaffold, governance.r6_experiment_freeze, governance.r6_experiment_script_lint, cli.r6_studio_client_smoke, cli.r6_operator_authored_replay, cli.r6_studio_client_cli_parity.
