# Contract: `studio smf diff --target` (MG-3437)

Option: `--target TRACK:N` or `TRACK:N-M` (JSON param `target`), syntax and cell rules of
specs/3436-mg-3436-plan-cell-edit-isolation/contracts/cell-scope.md. Applies to every `--what`.

Added result fields (only with `--target`):

| field | type | meaning |
|---|---|---|
| `target` | string | normalised scope text (`TRACK:N` or `TRACK:N-M`) |
| `out_of_scope_changes` | integer | notes in one file's note multiset and not the other's, outside the cell |
| `in_scope_changes` | integer | the same count inside the cell |

A note is the 6-tuple (track index, onset, pitch, duration, velocity, channel). Inside the cell: track index equals the
cell's track in its own file and onset in `[begin, end)` of its own file. Every other field and `identical`/`outcome`
are unchanged.

Refusals (exit as other validation refusals, nothing printed but the error): `studio.validation.smf.scope.syntax`,
`studio.validation.smf.scope.unknown_track`, `studio.validation.smf.scope.ambiguous_track`,
`studio.validation.smf.scope.metre`; `studio.usage.target` when the two files' ticks per quarter note differ.
