# Contract: `mg_evidence issue-report`

```
mg_evidence issue-report add --song DIR --author NAME --text TEXT --from S --to S --renderer NAME [--heard-utc T] [--where TEXT] [--json]
mg_evidence issue-report list --song DIR [--json]
```

- add, exit 0: one event appended; result {schema mg.evidence.issue_report/1, seq, issue}.
- Exit 2 `evidence.usage.argument`: missing text, range, renderer or author; a value that is not a number or time.
- Exit 5 `evidence.issue.range`, `evidence.issue.no_revision`, `evidence.issue.revision_changed`, `evidence.issue.record`
  (the record API refused); nothing is written.
- list, exit 0: {schema mg.evidence.issue_list/1, issues: [{seq, author, recorded_utc, text, where, excerpt, renderer,
  heard_utc, revision}]}; a field an older event lacks is the text `absent`.
