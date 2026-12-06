# Data model: MG-697

- **Script line** (input): `{command: string, params?: object, base_revision?: string|{$ref}, schema?: "mg.studio.cli/1"}`;
  any params value may be `{"$ref": "N.path"}`.
- **Transcript header**: `{kind: "header", schema: "mg.studio.script.transcript/1", build: {sourceCommit, compiler,
  buildType, engineVersion, fpMode, qt}, binary_sha256 (informational, may be null), script_sha256, lines, atomic,
  continue_on_error, target_branch, start: {input_sha256|null, branch, revision, content_hash}, seed|null, clock|null,
  dry_run}`.
- **Line record**: `{kind: "line", line, command, request, request_sha256, exit, error_code|null, result_sha256, branch,
  revision|null, content_hash|null, providers: [string]}`.
- **Summary**: `{kind: "summary", outcome: committed|unchanged|completed|failed, lines, ok, failed, first_failed|null,
  draft|null, commit: {revision, content_hash}|null}`.
- **Draft branch**: name `script-<first 12 hex of script sha256>` (then `-2`, `-3`, ...), kind Draft, never deleted.
- State: atomic run = start -> draft created -> lines -> (all ok and changed) one target commit | (any failure) target
  untouched, draft kept.
