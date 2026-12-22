# Contract: `midigenesis aliases` options (MG-3841)

| Invocation | Output | Exit |
|---|---|---|
| `aliases` | unchanged | 0 |
| `aliases --resolve TEXT` | unchanged | 0 |
| `aliases --scope` | the scope statement, one line | 0 |
| `aliases --profiles` | one profile line per preset, then `<n> profiles` | 0 |
| `aliases --page` | the generated block | 0 |
| `aliases --check-page FILE` | `alias page current: FILE` | 0 |
| same, stale | `[aliases.page_stale] line <k>: ...` on stderr | 6 |
| same, marker missing | `[aliases.page_markers] ...` on stderr | 6 |
| same, unreadable | read error | 3 |
| two options, or a positional | usage | 2 |
