# Data model: MG-3640

## Registration (verdict field `e1.registration`)
- step: step id or null; status: `new` | `grandfathered`; source: `builtin_list` | `grandfathered_file` |
  `step_record` | `default_new`; utc: record time or null; since: E1_SINCE; note: why a record was ignored (optional).

## E1 report (verdict field `e1`)
- rule: {id "E1", definition "lead-interval-entropy/1", max_drop 0.2, report_only, log_base 2}
- lead: track name; final / o: {entropy (bits or null), intervals (count), onsets (count)}
- delta: final - O rounded to 12 decimals, or null; outcome: `pass` | `fail` | `unmeasured`
- codes: [] | ["e1_entropy_drop"] | ["e1_unmeasured"]; blocking_mode: bool (new step and not report-only);
  blocking: bool (blocking_mode and outcome fail); registration: as above.

## Rule hashes (verdict field `rule_hashes`, beside `rules_stamp`)
- files: {"accept.py": sha256, "review_evidence.py": sha256}
- rules: list ordered by id, each {id, functions [qualified names], enabled, blocking_mode, code_sha256}

State: a step moves new -> grandfathered only by listing it (file) or by a record dated at/before E1_SINCE.
