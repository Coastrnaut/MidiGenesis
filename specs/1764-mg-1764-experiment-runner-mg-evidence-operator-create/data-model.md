# Data model: Fresh isolated workspace per study cell (MG-1764)

## Started journal line (kit run `attempts.jsonl`, existing line, three added fields)

| Field | Type | Meaning |
|---|---|---|
| workspace | text | `work/<cell id>` (relative to the run folder, `/` separators) |
| cache | text | `work/<cell id>/cache` |
| workspace_listing_sha256 | 64 hex | sha256 of the cell folder's listing at start (research.md) |

Lines written before this feature lack the fields; readers treat them as absent.

## Operation context

`cacheDir`: the cell's cache folder (beside the existing `workDir`).

## Replay result (`mg.kit.replay/1`, two additions)

| Field | Type | Meaning |
|---|---|---|
| attempts[].result | text | adds `refused: receipt of another cell <file>` and `refused: receipt sequence <file>` |
| refused_receipts | integer | cells whose receipt was refused |

## Receipt (`mg.kit.response/1`, unchanged)

`attempt_id`, `seq`, `mode`, `request_sha256`, `response`.

## States

A cell: planned → started (workspace logged) → terminal; its folder exists only between started and terminal.
