# CLI contract: MG-1180

All commands: `mg_ledger [--root DIR] spec-archive ...`. Exit 0 no findings, 1 findings, 2 bad option or unreadable
input. Read-only; every Git call carries `-c protocol.allow=never`; no tag is read by `resolve`.

| Command | Output |
|---|---|
| `spec-archive catalog-check [--base REV]` | findings, then `spec archive catalog: OK (<n> retired rows, <m> protected rows)` or `spec archive catalog: <n> findings` |
| `spec-archive protected-check` | `PROTECTED_CHANGED <path>` per differing `bytes` row, `PROTECTED_MISSING <path>` per missing path, then `protected paths: OK (<n>)` or `protected paths: <n> changed` |
| `spec-archive resolve MG-NNNN FILE [--out PATH]` | raw bytes to stdout or PATH; on failure nothing written and one `ARCHIVE_...` finding |
| `spec-archive tag-check` | `TAG_UNAUTHORIZED <tag>` or `TAG_MOVED <tag> <commit>`, then `archive tags: OK (<n>)` or `archive tags: <n> findings` |

Validators (`mg_ledger validate` and the spec-path readers) use `resolve` for features with retirement rows; output
for every other feature is unchanged.
