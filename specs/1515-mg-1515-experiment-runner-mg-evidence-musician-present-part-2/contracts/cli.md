# Contract: `mg_evidence run-report`

```
mg_evidence run-report (--song DIR)... | --songs PARENT [--failed-only] [--json]
```

- Exit 0: table `song state class code repair_tried repairs last_repair_outcome` (tab separated, header first).
- Exit 2 `evidence.usage.argument`: no song, both forms, a song twice.
