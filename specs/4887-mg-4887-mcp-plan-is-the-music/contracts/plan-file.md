# Contract: plan files and songs over MCP

## A plan file that is open

Checked before every tool whose arguments name an open project (`p_…`) or a candidate (`c_…`). A project without a file is not checked.

| File now | `workspace.open_project` | call that names a project and no candidate | call that names a candidate |
|---|---|---|---|
| same plan | as before | as before | as before |
| different plan | the file as it is now, `plan_notice` | refused, `mcp.workspace.file_changed` | works, `plan_notice` |
| not usable as a plan | refused with the reason (`mcp.workspace.invalid_plan` and others); the old state stays | refused, `mcp.workspace.file_changed` | works, `plan_notice` |
| gone | works, `plan_notice` | works, `plan_notice` | works, `plan_notice` |
| private | refused as private | refused as private | refused as private |

`plan_notice` is a string, there only when there is something to say. It stands in the answer schemas of `workspace.open_project`,
`edit.apply` and `export.midi`; other tools add it when their answer schema is open.

Named differences, in this order: `title`, `tempo 96 to 120`, `key D minor to C major`, `time signature 4/4 to 3/4`, `sections`, `chords`,
`number of tracks 3 to 4`, `notes of 2 of 4 tracks`, `names or sounds of 1 of 4 tracks`; else `the plan text`. No name, title or path.

## `workspace.open_song`

| Field | When | Meaning |
|---|---|---|
| `mgl` | always | the song's plan text, as before |
| `plan_matches` | always | this plan, compiled, gives exactly this song |
| `plan_note` | does not match | a sentence that says so |
| `notes_mgl` | does not match | MGL text with the exact notes, from byte `notes_from`, at most 131072 bytes, cut after a line when there is one |
| `notes_mgl_bytes` | does not match | length of the whole text |
| `notes_next` | does not match | the next `notes_from`; -1 at the end |

New optional argument `notes_from` (integer, at least 0). Beyond the end: empty text, `notes_next` -1.
