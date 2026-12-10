# Contract: project text save refusal messages (MG-1092b)

The project file's atomic text save returns these typed refusals. Only the `io.backup` row changes.

| Step that failed | Code | Message |
|------------------|------|---------|
| create temporary file | `io.open` | `cannot create temporary file for '<path>'` |
| write or flush | `io.write` | `write failed; original preserved` |
| backup of the original | `io.backup` | `cannot create backup of '<path>'; original preserved` (was: `cannot create backup; original preserved`) |
| replace | `io.rename` | `atomic replace failed: <system message>` |

Invariant on every refusal: the original at `<path>` is unchanged and no temporary file remains.
