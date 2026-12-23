# Data model: MG-3361

## Take (in the flow record, key `takes`, append-only per flow)

| Field | Rule |
|------|------|
| `n` | 1, 2, ... in order |
| `lineage` | `fresh_draw` \| `selection` \| `replay` \| `re_render` |
| `plan_sha256` | sha256 of the reviewed plan text that was compiled |
| `seed` | the engine seed (null only for take 1 of an older flow) |
| `build` | {version, exe_sha256} |
| `midi_sha256` | sha256 of the song's SMF bytes at that revision |
| `revision` | the draft revision id |
| `attempts` | only `selection`: the attempt count |
| `replay_of` | only `replay`: n of the newest earlier take with the same plan, seed and build |
| `seed_from`, `seed_to`, `build_from`, `build_to` | only `re_render`, against the newest earlier take |
| `note` | only take 1 of an older flow: "recorded before takes" |

`approved_take`: n of the approved take; cleared approval on regenerate.
