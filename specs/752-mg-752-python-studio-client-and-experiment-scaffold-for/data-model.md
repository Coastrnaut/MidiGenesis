# Data model: MG-752

- **Client call record** (transcript v1 `studio` child record + optional closed `client` object in the child definition of transcript.schema.json): command_id, args_sha256 (sha256 of canonical JSON args), exit, envelope_sha256, revision_content_hash.
- **Rejected client call**: transcript `rejected` record (verb `studio`) with code `op.usage.unknown_request`, `op.validation.params`, `op.validation.provider` or `op.validation.secret_like`; the field is in StudioError, never in the transcript.
- **Experiment folder** `docs/lab/experiments/<name>/` (name `[a-z0-9-]+`, new): prereg.md (23 `- **Field**: value` lines), run.py, fixtures.json (`{"fixtures": [{"path", "sha256"}]}`), results/.
- **prereg.lock.json**: `{"schema": "mg.r6.experiment.lock/1", "prereg_sha256", "run_sha256", "fixtures_sha256", "lint": [{"rule", "file", "line"}]}`.
- **Lint rules**: unseeded-random, wall-clock, unlisted-read, subprocess-or-socket, hash-order.
