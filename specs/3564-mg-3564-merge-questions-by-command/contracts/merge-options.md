# Contract: the merge window's questions as command options

| Window question | `studio branch merge` | `midigenesis_ws merge` |
|---|---|---|
| Merge from | `--from SOURCE` (existing) | `--from SOURCE` (existing) |
| Scope: active track only | `--track ID` | `--track ID` |
| Scope: bar range, From bar, To bar | `--bars FROM-TO` | `--bars FROM-TO` |
| Choice for each conflict (default keep current) | `--answers KEY=CHOICE,...`, `*=CHOICE` for the rest | same |
| Merge | without `--dry-run`, with `--base-revision` (existing) | `--apply` with `--base` (existing) |

Refusals, nothing written:

- `--track` with `--bars`, a bad `--bars` or a bad `--answers` text: usage error (`studio.usage.merge_options`, exit 2; `ws.cli.usage` in `midigenesis_ws`, its usage exit code). The shared action itself refuses such a request with `ws.merge.options`.
- A key that is not a conflict of this merge, a key twice, or a choice not allowed for that conflict: `ws.merge.resolution`.
- A conflict without an answer: `ws.merge.conflicts`, exit 7, as today.

The report gains `answered` (array of `KEY=CHOICE`) when `--answers` is given. The MCP tools and promotion are unchanged.
