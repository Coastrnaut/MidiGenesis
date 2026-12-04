# Quickstart: RP-173

```bash
git fetch origin
python -I docs/lab/eng-support/tools/rp173_trace.py --rev origin/main --json docs/lab/eng-support/rp173-data.json --md-out <scratch>/tables.md
python -I docs/lab/eng-support/tools/rp173_trace.py --rev <recorded commit> --json <scratch>/again.json   # must equal rp173-data.json
```

Expected: 32 features, every FR/SC classified, per-feature sums equal row counts, the report counts equal the JSON totals.
