# Data model: MG-806 (E50)

- **Item**: id, code, stage, origin ("example" or song id), sha256, fixes offered (count), fixed_sha256, mined.
- **Attempt**: item id, arm (A..D), info, status (observed, excluded), outcome, errors_before, errors_after,
  reply_sha256, success.
- **Code row**: code, stage, mined, items, success per arm, mean differences C-B, D-C, B-A.
- **Result**: outcome, primary {metric, estimate, interval, interval_method, p_raw, test, sided, mde, mde_unit, n,
  n_items}, secondaries [{id, p_raw, estimate, ...}], secondary {...}, coverage. Files: items.json, per-code.json,
  attempts per arm in attempts.jsonl (runner).
