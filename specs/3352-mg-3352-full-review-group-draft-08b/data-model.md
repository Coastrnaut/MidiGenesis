# Data model: MG-3352

## Stage status (in the flow record `studio.song`, key `stages`)

| Field | Type | Rule |
|------|------|------|
| `plan`, `render`, `export` | object | always all three once a run of this build saved the record |
| `status` | string | `done` \| `failed` \| `not_reached` \| `not_requested` (`not_requested` only for export) |
| `code`, `message` | string | only with `failed`; the error's code and message |
| `revision`, `content_hash` | string | only render `done` |
| `files` | array of {format, written} | only export; one entry per requested file in write order |

Transitions per run: each stage starts `not_reached`; plan becomes `done` or `failed`; render only after plan `done`;
export only after render ends. After a failed render export covers only the plan file: `done` when `--plan-out` was
written, `failed` when that write failed, `not_reached` when none was asked; the MIDI entry is `written: false`.

## Recover offer (output only, not stored)

| Field | Rule |
|------|------|
| `plan_sha256` | sha256 of the stored reviewed plan text |
| `commands` | the two command lines of research R4, with the brief path and `FILE` as placeholder |
