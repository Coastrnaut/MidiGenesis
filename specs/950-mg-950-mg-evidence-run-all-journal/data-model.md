# Data model: MG-950

All documents are evidence.py's, byte for byte (`dumps`: indent 2, sorted keys, final newline; journal lines
`canon_json`: compact, sorted keys, UTF-8).

## Plan (midigenesis.r6.evidence_plan.v1), plan.json
- schema, registry_entries (int), order [Exx], only (Exx | null), rerun_all (bool).
- entries [{id, depends_on [Exx], cost, decision, reason, reuse?, blocked_by?}].
- decision is one of entry_hash_mismatch, not_run, blocked, reuse, run.

## Journal record, journal.jsonl line
- seq (int, from 1, increasing), event (start | done), stage (plan | Exx | summary | bundle), inputs_sha256 (hex).
- On done only: outputs {run-relative path: sha256} (sorted) and status (entry status | {}).
- checksum = sha256(canon_json(record without checksum)).
- Lifecycle per stage: start, then done. A stage with start and no done re-runs on resume.

## Resume record (midigenesis.r6.resume.v1), resume.json
- records, torn ({line, reason} | null), reused [stage], rerun [stage], first_rerun ({stage, reason} | null),
  removed [path], verify (bool), deviations [text].

## Entry status (summary entries[])
- ran or failed: id, status, runner_exit (int | null), result_outcome, reason, manifest_sha256, folder, songs,
  rerun_because?.
- reused: id, status reused, reason, reuse {matched, manifest_sha256}.
- not_run, entry_hash_mismatch: id, status, reason. blocked_by: id, status, blocked_by [Exx], reason.
- New reason values (declared): `missing_key: <key> in E-NN/<file>` and `runner start failed: <detail>`.

## Summary (midigenesis.r6.evidence_summary.v1), summary.json
- schema, run_id, out, outcome, mode (registered | dev), only, rerun_all, registry_sha256, plan_sha256, selfcheck.
- counts {ran, reused, not_run, failed, blocked_by, entry_hash_mismatch}, entries [entry status in plan order].
- outcome is one of selfcheck_failed, entry_hash_mismatch, run_failed, complete; or stale_journal with reason, and
  then no other field except schema and run_id.
