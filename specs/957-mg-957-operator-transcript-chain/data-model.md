# Data Model: operator transcript (MG-957)

| Record kind | Fields (besides seq, prev_sha256, sha256) |
|---|---|
| header | kind, schema mg.r6.operator.transcript/1, session, wrapper_version, entry, plan_sha256, build, operator_guide_sha256, skills [{path, sha256}] |
| child | kind, verb, template, argv, cwd, exit, stdout_sha256, stdout_bytes, stderr_sha256, stderr_bytes, env_sha256, files [{path, sha256, bytes}], runner_result_sha256, envelope_revision, envelope_content_hash (+ client for the Python client only) |
| rejected | kind, verb, code, arg_index |
| verdict | kind, verb, outcome, step |

Build record per program: version_sha256, source_commit, source_dirty, build_type, compiler, preset, binary_sha256_info.

Sidecars: blobs/<sha256> (raw bytes), inputs.jsonl `{"after_children", "path", "sha256"}` compact lines,
scratch-state.json `{"children", "files": {path: sha256}}` (Spaced), rejected.jsonl `{"record_sha256", "verb", "argv"}`.
