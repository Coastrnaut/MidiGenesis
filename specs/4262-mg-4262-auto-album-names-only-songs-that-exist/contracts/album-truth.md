# Contract: what the replies say about songs (MG-4262)

## 1. `studio auto album`, a text that does not compile

Exit code 5, error code `orch.auto.loop.plan`. Message, one part for each such track in album order, joined by "; ":

```text
track t2 "Second" (line 7): [mgl.syntax.chord] <the compiler's message>; ... Nothing was written.
```

The line is left out when the compiler gives none. The app shows the same code and message.

## 2. `studio auto album`, a track that produced no song

Exit code 0.

| Field | Value |
|---|---|
| `outcome` | `tracks_missing` where it would have been `satisfied`; any other outcome stays |
| `track_branches` | `""` at the place of the track |
| `missing_tracks` | `[{"track", "title", "code"}]`; absent when no track is missing |
| `warnings` of the reply | `track t2 "Second" has no song (plan_malformed:...); the album is saved without it` |
| the saved album | the track is there without a song; also when the brief named an older song for it |

## 3. Warnings of the compiler

| Command | Warnings | Swaps |
|---|---|---|
| `midigenesis_ws album add-track` | `warnings` (list), as text one line `warning: ...` each | `engine_swaps` |
| `studio album add-track` | the `warnings` of the reply | `result.engine_swaps` |
| `studio auto run` | the `warnings` of the reply | `result.engine_swaps` |
| `studio auto album` | the `warnings` of the reply, each with `track t2: ` in front | `result.track_warnings` |

A warning is `<code>: <sentence>`. All these fields are absent, and the `warnings` of the reply are as before, when there is nothing to say.
For a run they are about the final song.

The number `engine_swap_count` of MG-4274 is there also when it is 0, so that "no swap" and "nobody looked" differ:

| Reply | Number | Why |
|---|---|---|
| `midigenesis_ws album add-track --json` | yes, at the top | no experiment reads it |
| `studio auto run --arm best-of-n` | yes, of the final song | MG-4274; E29 does not use this arm |
| `studio auto run`, the other arms | no | the registered experiment E29 records it |
| `studio auto album` | no | the registered experiments E31 and E32 record it |
| `studio album add-track` | no | the registered experiments E31 and E32 record it |

Where the number is not given, an absent list means that every asked engine played.

## 4. What stays

Replies, songs, albums and run records without a mistake, a missing song and a warning are byte for byte as before, apart from the number of
part 3. No stored record is read differently.
