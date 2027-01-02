# Contract: what an archive leaves out

Texts: see "New wording for the owner" in [plan.md](../plan.md). At most 10 names, then ` and N more`.

| Route | Text | JSON |
|---|---|---|
| `midigenesis_ws export` | lines `left out: ...` on standard output | `leftOut` (as before), `withoutReadableCopy` |
| `studio export --format archive` | the result, and a warning `studio.export.left_out: ...` when copies are missing | `left_out`, `without_readable_copy` |
| studio | status line | - |
| `check-archive` | first line and the list "not shown by this check" | `without_readable_copy` (names), `not_established` |

`withoutReadableCopy` and `without_readable_copy` of an export: `[{"branch", "revision", "reason"}]`, only present when not empty. In `check-archive` the key holds branch names, because an archive does not
record the reason; it is only present when not empty.

Exit codes: 0 when copies are missing. A refused size: 3 with `ws.archive.too_large` on both command lines, as for the 64 GiB limit. Any other refusal by the import's checks keeps the code
of that check. A refusal changes no file.
