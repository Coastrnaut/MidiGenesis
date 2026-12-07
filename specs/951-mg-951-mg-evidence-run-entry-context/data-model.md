# Data model: MG-951

## Run state (RUN_OUT/.mg-run/state.json, transient)
- entry (Exx), mode (dry | registered), mock (bool), seeds [int], out_dir (absolute, never written to a run file).
- bin_dirs {config: folder}, fixture_manifest (object | null), songs_dir, run_id (songs run folder name).
- fallback_active (bool), methods_refused [method id].

## Call file (one per step, RUN_OUT/.mg-run/call.json, overwritten per step)
- studio: program, config, args [string], request (object | null), timeout (300), poll (bool), env {name: value} |
  null, cwd | null, label | null.
- setup: config, source, into, seed. mcp: config, workspace, calls [[tool, arguments]], grants [string], timeout.
- legacy: config, args, timeout (900). keep-song: path, arm, unit, seed, model, command, sources [path].
- song-path: arm, unit, seed, ext. exclude: unit, reason. note: text. recorded: path. declare: deviations [text].

## Step answer (stdout JSON)
- exit (int | "timeout" | null), plus per kind: envelope, answers [{ok, data, error_code, text} | null], stdout text,
  path, bytes_path, last_poll.
- error {type: RuntimeError | ValueError | TechnicalFailure, message}.

## Attempt line (attempts.jsonl), `json.dumps(dict(rec, seq=n), sort_keys=True)`
- check: step, status, detail.
- call: program, config, args, exit, ok, error_code, envelope_sha256, perturbation?, endpoints?, poll?,
  poller_start_attempts?.
- setup: program midigenesis_ws, config, args, exit, ok, error_code, envelope_sha256.
- mcp: program midigenesis_ws_mcp, config, tool, grants, exit, ok, error_code, answer_sha256.
- legacy: program midigenesis, config, args, exit, stdout_sha256.
- exclusion: unit, reason. stats: function, method.
- technical_failure: source recorded_input, path, reason; or source studio_key, key, path (condition 10, declared).

## Recorded listing line (recorded/index.jsonl)
- run_id, call, seq, path recorded/call-NNNN.json, sha256, program, config, argv [program, "studio", args...], exit.

## Song index row (songs/index.csv; header file, kind, experiment, arm, unit, seed, model, sha256, command)

## Analysis report (RUN_OUT/.mg-run/analysis.json, transient)
- Written with `json.dumps(report)` WITHOUT sort_keys, and read by the tool in document order, so that MG-952's
  renderer can reproduce Python's repr of objects in their insertion order.
- result (object) | exception {type, text}; deviations [text]; raw_not_representable (text | null).
- stats_calls [{function, method}]; cluster_bootstraps [int]; notes [text]; last values of calls and exclusions.

## Manifest (manifest.json; run_experiment.py Run.manifest, every field) and result (result.json; finish fields)
- Unchanged schemas midigenesis.r6.run_manifest.v1 and midigenesis.r6.result.v1.
