# Data model: MG-697

Transcript values are never null: an empty string or 0 means none (keeps the schema strict in the bounded validator).

- **Script line** (input): `{command: string, params?: object, base_revision?: string|{$ref}, schema?: "mg.studio.cli/1"}`;
  any params value may be `{"$ref": "N.path"}`.
- **Transcript header**: `{kind: "header", schema: "mg.studio.script.transcript/1", build: {sourceCommit, compiler,
  buildType, engineVersion, fpMode, qt}, binary_sha256 (informational, "" when unreadable), script_sha256, lines,
  atomic, continue_on_error, target_branch, start: {input_sha256 ("" with --project), branch, revision, content_hash},
  seed ("" = not given), clock ("" = not given), dry_run}`.
- **Line record**: `{kind: "line", line, command, request, request_sha256, exit, error_code ("" on success),
  result_sha256, branch, revision, content_hash, providers: [string]}`.
- **Summary**: `{kind: "summary", outcome: committed|unchanged|completed|failed, lines, executed, ok, failed,
  first_failed (0 = none), draft ("" = none), commit_revision, commit_content_hash, commit_error ("" = none)}`.
- **Draft branch**: name `script-<first 12 hex of script sha256>` (then `-2`, `-3`, ...), kind Draft, never deleted.
- State: atomic run = start -> draft created -> lines -> (all ok and changed) one target commit | (any failure) target
  untouched, draft kept.
- The `studio run` envelope result (not the transcript) reports `first_failed`, `draft` and `commit` as null when none.
