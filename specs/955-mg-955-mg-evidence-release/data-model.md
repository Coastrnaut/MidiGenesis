# Data Model: MG-955

- **Release manifest** (midigenesis.r6.release_manifest.v1): schema, of_record (bool), evidence {source_commit, preset,
  compiler}, run {folder, mode run|bin_root|dev_bin, outcome, counts}, bundle {path, sha256, content_root,
  environment_root, verify}, selfcheck {outcome, failed[]}, entries[], holm {families[{family, m, p1_named[]}],
  round_level {m, count, threshold, met}}, steps[], reproduce {outcome, reason}, e26 {outcome, reason}, drift,
  citations, claim_statuses {reason id: status}, outputs {relative path: sha256} (excluding README.md and
  release-manifest.json), outcome assembled | assembled_with_findings. Key order as evidence.py:2863-2889.
- **run_failed document**: schema, outcome run_failed, run, steps, reason.
- **Assemble summary** (stdout): schema, outcome, of_record, out, entries (count), steps [{name, exit, outcome}].
- **Entry row**: id, weight, family, p_raw, adjusted_p, round_adjusted_p, outcome, result re-run|reused|not_run, reason
  (rules evidence.py:2748-2760).
- **Step record**: name, exit (int or null for a citations start failure), outcome (string or null), error (scrubbed).
- **Release check** (midigenesis.r6.release_check.v1): schema, outcome verified|defects, defects [{code, detail}] in the
  order incomplete (registry order, then unregistered sorted), hash_mismatch (bundle, verify, roots, outputs sorted),
  selfcheck_failed, claim_status_mismatch, holm_mismatch (sorted keys), reproduce_differs; of_record; findings {drift,
  citations, e26, claim_statuses}.
- **Release table list** (midigenesis.r6.table_list.v1): tables [{id, results}], numbers [{id, result, field}].

Findings rule: assembled_with_findings when drift is not clean, citations not pass/ok, reproduce not reproduced, the
self-check not pass, or any step exit other than 0.
