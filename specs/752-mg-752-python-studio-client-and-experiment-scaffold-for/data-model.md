# Data model: MG-752

- **Client call record** (transcript v1 child record + `client` object): command_id, args_sha256 (sha256 of canonical JSON args), exit, envelope_sha256, revision_content_hash.
- **Rejected client call**: transcript `rejected` record with code `client.unknown_command` or `client.schema` and field.
- **Experiment folder** `docs/lab/experiments/<name>/` (name `[a-z0-9-]+`, new): prereg.md (23 `- **Field**: value` lines), run.py, fixtures.json (`{"fixtures": [{"path", "sha256"}]}`), results/.
- **prereg.lock.json**: `{"schema": "mg.r6.experiment.lock/1", "prereg_sha256", "run_sha256", "fixtures_sha256", "lint": [{"rule", "file", "line"}]}`.
- **Lint rules**: unseeded-random, wall-clock, unlisted-read, subprocess-or-socket, hash-order.
