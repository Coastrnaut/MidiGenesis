# Contract: `mg_evidence song-report`

```
mg_evidence song-report --chart FILE --dialect funk|industrial [--before FILE] [--json]
```

- Exit 0: the report; text is one line per section: `<name> #<occ> <source> authored=<n> engine=<n> +<added> -<removed> unknown: <list>`.
- Exit 2 `evidence.usage.argument`: missing --chart or --dialect, unknown dialect.
- Exit 3 `evidence.io.read`: a chart cannot be read.
- Exit 5 `evidence.song_report.chart`: the builder cannot build a chart (its message).
