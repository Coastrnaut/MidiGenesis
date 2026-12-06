# MG-737 (R6-184) evidence: operator transcript as hash-chained evidence

- Wrapper: scripts/experiments/studio.py writes `mg.r6.operator.transcript/1` (hash chain, chain-head.txt, header and
  child provenance, `rejected` records, secret-like argument refusal); `op verify [--chain] [--schema]`.
- Schema: docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json (every string bounded).
- Tests (tests/r6/operator/transcript/, registered by transcript.cmake): governance.r6_operator_transcript_schema,
  governance.r6_operator_transcript_chain (13 planted tamper cases, each broken at the expected record; log
  chain-tamper.log), governance.r6_operator_transcript_redaction (9 secret shapes on new and existing sessions,
  nothing stored); MG-729 wrapper tests unchanged and passing (operator-tests.log).
- Full Release suite on the slot after `git merge main` (full-suite.log): 1460/1465; the five failures are
  test_studio (GUI timing flake jobsResponsiveCancelTimeoutRetry), policy.repo_hygiene, governance.quality_gate and
  governance.quality_gate_negative (the planted secret values lacked the FAKE marker; fixed in 0cca289c1, the four
  tests pass on rerun) and governance.r6_studio_catalog_covers_entries (R6-145/R6-151 plan references to commands of
  pending features whose referencing features passed on main; not touched by this branch).
- Offline, 0 USD, no provider contact; no product source changed.
