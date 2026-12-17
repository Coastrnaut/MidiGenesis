# Contract: `midigenesis experiment arm`

```
midigenesis experiment arm ARM.json --workspace DIR [--rerun ITEM] [--max-wait S]
midigenesis experiment arm --status --workspace DIR
midigenesis experiment arm merge A/arm-receipt.json B/arm-receipt.json --out OUT.json
```

- Workspace: `arm.json` (pin), `items/<id>/item.json`, `items/<id>/run-<n>/` (the experiment workspace),
  `arm-receipt.json`.
- stdout: one JSON line per item as it ends, then the arm receipt summary line. stderr: refusals as
  `{"error": "..."}`.
- Refusals: `arm.mixed` (pin differs, or merge of two labels), `arm.declaration` (invalid declaration), `arm.workspace`
  (not an arm workspace / not empty).
- Exit: 0 all items finished; 3 stopped (QUIET, pressure, cap) or an item unfinished or failed; 2 refused.
- Merge: arm receipts of the same label only; the result lists items of both with their workspace names as prefixes.
