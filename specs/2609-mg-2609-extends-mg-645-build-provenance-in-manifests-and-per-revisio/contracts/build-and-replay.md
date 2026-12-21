# Contract

## `studio song replay [--branch NAME]` (read only)

Result `mg.studio.song_replay/1`:

- `outcome`: `reproduced` (every planned version replays), `differs`, `nothing_to_replay`
- `branch`, `head`
- `versions[]`: `revision`, `sequence`, `operation`, `author`, `author_type`, `model` (text or null), `build` (index in
  `builds`), `state`, `reason` (only for `not_replayable` and `failed`), `music_sha256`, `replay_sha256` (or null)
- `counts`: number per state
- `builds[]`: `toolchain`, `missing[]`, `differs_from_running[]`
- `first_difference`: null, or `revision`, `sequence`, `state`, and for `differs` `track`, `track_name`, `event`
  (0-based), `kept` and `replayed` (each `tick` and `event`, or null when that side has ended)
- `not_established[]`: sentences

Exit 0 for every outcome. Codes: `studio.replay.limit` (more than 10 000 versions), `ws.service.metadata` (damaged record).

## Export settings (`generation_settings.json`)

Adds `environment.toolchain` (nine values and `missing`) and `creation`. All earlier keys keep their meaning; the
bundle's list names `environment.toolchain` as build dependent.

## `midigenesis reproduce FILE`

When `manifest.json` of the schema `midigenesis.bundle` lies beside FILE, every file it lists is checked first. A missing
or changed file, or a list that names a path outside the folder: exit 4, `[bundle.changed] <file>: <reason>`.

## `midigenesis_ws validate`

`auditChain.builds`: `[{"build": text, "rows": n}]` with `build` = "<engine version> <source commit>", and
`auditChain.withoutBuild`. The build of an audit row is outside the hash chain.

## Experiment run record

`environment.actual.toolchain` as above. A pin does not compare it; `build_id` still decides.
