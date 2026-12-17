# Data model: MG-3640

## Registration (verdict field `e1.registration`)
- step: step id or null; status: `new` | `grandfathered`; source: `builtin_list` | `grandfathered_file` |
  `step_record` | `default_new`; utc: record time or null; since: E1_SINCE; note: why a record was ignored (optional).

## E1 report (verdict field `e1`)
- rule: {id "E1", term "melody.interval_entropy", side "chart", source (scorer CHART term), max_drop 0.2, bins 13, normaliser log2(13), report_only}
- lead: track name; final / o: {norm (0..1 or null), bits (or null)}
- delta: normalised final - O rounded to 12 decimals, or null; delta_bits: the same in bits (report only); outcome: `pass` | `fail` | `unmeasured`
- codes: [] | ["e1_entropy_drop"] | ["e1_unmeasured"]; blocking_mode: bool (new step and not report-only);
  blocking: bool (blocking_mode and outcome fail); registration: as above.

## E1 additions (decision 168)
- moving_intervals: {final, o, final_source, o_source} (scorer "N moves" or computed); flags: [] | ["e1_short_lead"]

## Lane counts (verdict field `lane_counts`, decision 171; report only)
- lanes: {lane: {o, cand, delta, density_o, density_cand, density_delta}}; bars: {o, cand}; note
- records[*].attack_count_changed and source.aligned {method, blocks}: reports, never refusals

## Hook survival (verdict field `hook`, decisions 161 and 163; report only)
- map: path name, sha256, id, status (`mapped` | `unknown` | `map_mismatch`), lead_track
- occurrences, exact, transposed, lost (counts), lost_at (first 5 "bar B beat X: keys -> keys")
- survival: (exact + transposed) / occurrences, or null with `reason`; label: "lead/hook replaced" when survival == 0
- Without --hookmap: the string "not measured (no hook map supplied)".

## Rule hashes (verdict field `rule_hashes`, beside `rules_stamp`)
- files: {"accept.py": sha256, "review_evidence.py": sha256}
- rules: list ordered by id, each {id, functions [qualified names], enabled, blocking_mode, code_sha256}

State: a step moves new -> grandfathered only by listing it (file) or by a record dated at/before E1_SINCE.
