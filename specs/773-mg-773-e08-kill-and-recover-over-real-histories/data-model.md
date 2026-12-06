# Data model: E08

- **History** (histories.json `histories[]`): id `h0000`, seed, song, steps [{op (commit | branch_commit | merge),
  song, accepted {revision, content_hash, score_hash} or null, duration_s}], stop {step, op, moment_s, killed (bool)}.
- **Recovery**: reopen_s (null when it never reopened), reopen_tries, lost [{revision, reason}], state (consistent |
  detected | undetected | none for a missed kill).
- **Result**: outcome, primary {estimate, k, n, interval, p_raw, mde, rule_of_three}, secondary {recovery_time,
  partial_write, missed_kills, calibration}, coverage.
- Validation: op in the three values; one stop per history; a revision counts once.
