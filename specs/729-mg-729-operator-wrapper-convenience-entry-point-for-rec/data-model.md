# Data model: MG-729

- Session folder: out/r6-operator/<session>/ = transcript.jsonl, plan.json, catalog.json, scratch/. Name: `^[A-Za-z0-9._-]{1,64}$`.
- Transcript record (`mg.r6.operator.transcript/0`): header {kind, schema, seq, session, wrapper_version, entry, plan_sha256, build}; child {kind, seq, verb, template, argv, cwd, exit, stdout_sha256, stdout_bytes, stderr_sha256, stderr_bytes}; verdict {kind, seq, verb, outcome, step}.
- Plan (`mg.r6.operator.plan/0`): entry, runner_argv, runner_exit, steps[{step, program, config, argv, expected_exit[]}], binaries{program: {source_commit, version_sha256}}.
- Output envelope (`mg.r6.operator/0`): {schema, verb, ok, result | error{code, message}}.
- Outcomes: completed, step_unexpected_exit, verified, chain_broken, replayed, replay_mismatch.
- Exit table: ok 0, internal 1, usage 2, io 3, validation 5, refused 7.
