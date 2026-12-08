# Data Model: operator replay (MG-958)

Replay report (schema mg.r6.operator.replay/1): session, chain_head, build {recorded, replaying, differs, cross_build},
volatile_version, fresh (anchored), inputs [{path, sha256}], steps [{seq, template, command, verdict
identical|mismatch|refused, field, code, recorded, replayed, volatile_only, script_replay}], rejections [{seq, code,
replayed_code, verdict identical|mismatch|withheld, reason}], outcome replayed|replay_mismatch, first_mismatch, counts
{steps, identical, rejections, withheld}, identity_evidence.

Compared fields per step: exit, stdout_sha256, envelope_revision, envelope_content_hash, files, runner_result_sha256.
Build fields compared: source_commit, preset, compiler, build_type.

Report (op report): session, plan_sha256, build, children [{seq, verb, template, exit, stdout_sha256}], verdicts [{seq,
verb, outcome, step}], runner_result {sha256, outcome} | null.
