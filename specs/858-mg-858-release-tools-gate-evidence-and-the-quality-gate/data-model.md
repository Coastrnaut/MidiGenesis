# Data model: MG-858

- **Gate manifest** (`.autonomy/evidence/<MG>/<run>/manifest.json`): `feature`, `run_id`, `source_revision` (40 hex),
  `worktree_dirty` (must be false), `steps[]` {`name`, `command`, `exit_code`, `log`, `log_sha256`}.
- **Known-commits file**: one 40-hex sha per line, the revisions git knows as commits (driver output).
- **ctest -N list**: `revision: <sha>`, comment lines `#`, `[preset]` sections of names.
- **CI JSON**: `{"runs": [...], "run": {databaseId, headSha, status, conclusion, workflowName, url, jobs[]}}`.
- **Gate evidence report** (`verify --out`): schema `midigenesis.gate-evidence` v1 (unchanged).
- **Quality report**: schema `midigenesis.quality_gate` v1: `base_revision`, `test_run` {config, total, passed,
  failed[], not_run[], tests[]}, `probe` {metrics, role_profiles} or null, `criteria[]` {id, title, kind, status,
  evidence[], detail, problems[], static}, `scan_scope` {T10, T11}, `owner_criteria[]` {id, title, kind, status,
  waits_for, evidence_file, note, unblock}, `technical_gate`, `release_status`, `good_music_claim`,
  `minimum_human_evidence`, `limitations[]` (unchanged).
- **Parity record** (`tests/repo_check/parity/r6-283.json`): batch, mg, checks[] {check, tests[], replaces[], cases[]
  {case, old{exit, defects, defects_digest}, new{...}}}.
