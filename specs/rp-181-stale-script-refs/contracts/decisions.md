# Contract: decisions file and report

`out/rp181/decisions.json`: `{"schema": "rp181.decisions/1", "scan_total": N, "decisions": [Decision...]}` (see
data-model.md); one entry per scan line, keyed by `file:line:script`.

`docs/lab/process/stale-script-refs-rp181.md`:
1. Summary: scan total, counts per class, date, inputs (scan list, rename map, MG-869 commit).
2. Classification rule (D1) and update rule (D3), in plain words.
3. Per-file table: file | history | updated | noted | protected | gone | total.
4. Updated and noted lines: file:line | script | successor or retirement.
The per-file totals sum to the scan total.
