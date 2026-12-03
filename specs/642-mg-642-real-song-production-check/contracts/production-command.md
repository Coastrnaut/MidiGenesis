# Contract: `real_validation production`

```
real_validation production --out <evidence dir> --work <work dir> [--key-file <path>] [--spend-file <jsonl>]
    [--cap <usd>] [--budget <usd, default 3.00>] [--brief <text>] [--duration <seconds, default 200>]
    [--claude-model claude-opus-5-5] [--qwen-model qwen/qwen3.8-27b] [--local-url http://127.0.0.1:1234]
    [--effort medium] [--album auto|no] [--label <a-z0-9->] [--seeds 1..3, default 2]
    [--dry-run yes] [--resolve <request id> --choice abandon|retry [--acknowledge-duplicate-charge yes]]
    [--mock yes [--mock-script ok] [--stop-at before_send|after_send|after_result:<brief/stage/turn>] [--mock-claude-limit-usd <usd>]]
```

- Test seams (`--mock-script`, `--stop-at`, `--mock-claude-limit-usd`) are refused (exit 2) without `--mock yes`;
  `--mock-claude-limit-usd` replaces the campaign limit (the 80% stop line) so a budget stop can be shown with mocks.
- Exit: 0 song exported by the campaign with the campaign completed and nothing held; 2 usage (incl. test seams
  without `--mock yes`, an unknown `--choice`); 3 refused (preflight, key, price), held, failed, abandoned, budget stop
  (song may be finished offline, announced) or interrupted at a mock stop point; 4 tool error (workspace, campaign);
  with `--dry-run yes` 0 accepted / 3 refused; with `--resolve` 0 decision recorded / 3 refused (for example a retry
  of an uncertain billable request without `--acknowledge-duplicate-charge yes`).
- Cap: `min(--cap, 91.711733)`; committed = shared spend ledger total (dispatch without result counts its worst case).
- Files under `--out`: preflight.json, summary.json, campaign-view.json, stages.json, stages/<stage>.json (accepted
  checked outputs), stages/<stage>.turn<n>.refused.json (refused-turn reasons), wire-claude.jsonl, wire-qwen.jsonl, song/song.mgl, song/song.mgproj, song/song.mid, album-bible.json (when produced).
- Never: printing or storing the key or account label; content in wire logs; resending a held request; contacting a
  provider in dry run; using a real provider when `--mock yes`.
