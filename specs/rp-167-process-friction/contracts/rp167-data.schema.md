# Contract: rp167-data.json

Top-level keys (all required):
- `revision`: origin/main hash analysed.
- `period`: {first_commit_time, last_commit_time, commits, engineering_commits, research_commits}.
- `attempts`: {distribution: {"1": n, ...}, multi_attempt_r3_r5: [{id, attempts, ledger_commits[]}]}.
- `second_gate`: {by_cause: {cause: [ids]}, features: [{id, cause, secondary[], reference}] , batch_events: [{commit, ids[]}]}.
- `durations`: {rows: [{id, start, start_source, end, end_commit, hours}], median_hours, p90_hours, by_round{}}.
- `reopens`: [{id, commit, from, to}].
- `conflicts`: {merges_replayed, merges_conflicted, files: [{path, merges, examples[]}]}.
- `commit_classes`: {name: {count, examples[]}}.
Determinism: keys sorted, lists sorted by id or count then name; no wall-clock values.
