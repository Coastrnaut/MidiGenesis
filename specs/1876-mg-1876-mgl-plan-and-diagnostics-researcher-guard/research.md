# Research: MG-1876 (AC-3, AC-4)

- The seal of an experiment is `op freeze` (MG-752): it checks prereg fields, cost class and fixture hashes, then writes
  prereg.lock.json; the runner refuses a changed sealed file (freeze_mismatch). The method record
  scripts/experiments/validated_methods.json has `status` per method and `min_clusters` (12) for cluster_bootstrap_ci
  only; the evidence runner already reads it after a run (runner_checks.cpp clusterCountReason).
- Decision: a structured `design.json` beside prereg.md, optional (the prose prereg fields stay as they are).
  Rationale: the guards need numbers and payloads, which free text cannot give reliably; optional keeps old
  experiments byte-identical. Alternative: parse the prose fields (rejected: brittle).
- Decision: minima read by key (`min_clusters`, `min_n`) from the record; never a number in code.
- Decision: request comparison over dotted object paths; arrays whole; a varied path covers its subtree.
- Decision: credential names api_key, apikey, token, password, secret, authorization (case-insensitive, any depth) refuse
  before hashing; the message names the path, never the value.
- Decision: request_sha256 = sha256 of the canonical (sorted, compact) JSON of the request.
- Split (decision 322): AC-1 (REV-14 inclusion rules per brief) and AC-2 (conformance ablation) are separate parts.
