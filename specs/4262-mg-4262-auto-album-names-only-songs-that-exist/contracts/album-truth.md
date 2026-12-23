# Contract: what the replies say about songs (MG-4262)

## 1. `studio auto album`, a text that does not compile

Exit code 5, error code `orch.auto.loop.plan`. Message, one part for each such track in album order, joined by "; ":

```text
track t2 "Second" (line 7): [mgl.parse.bad_chord] <the compiler's message>; ... Nothing was written.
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
For a run they are about the final song. After a repair of some bars three warnings are worked out again from the notes, because the repair can take
them away or bring them: a CADENCE that is not realised, a VOICING without effect (both `mgl.compile.no_effect`) and notes between two degrees of a
TUNING (`mgl.compile.tuning_between`). The warnings about engines follow the list of swaps, bar by bar. Every other warning is about the text,
which such a repair does not change.

The number `engine_swap_count` of MG-4274 is there also when it is 0, so that "no swap" and "nobody looked" differ:

| Reply | Number | Why |
|---|---|---|
| `midigenesis_ws album add-track --json` | yes, at the top | no experiment reads it |
| `studio auto run --arm best-of-n` | yes, of the final song | MG-4274; E29 does not use this arm |
| `studio auto run`, the other arms | no | the registered experiment E29 records it |
| `studio auto album` | no | the registered experiments E31 and E32 record it |
| `studio album add-track` | no | the registered experiments E31 and E32 record it |
| `studio auto album-status`, the album loop panel | no | they show a run of `studio auto album` |

Where the number is not given, an absent list means that every asked engine played.

### The places that show an album run

`studio auto album-status` has `missing_tracks` and `track_warnings` of the stored run, as in the reply of the run, and leaves each out when the
run had nothing to say. A run stored before this feature has neither.

The album loop panel of the app has the list "Missing songs and warnings" (also its name for a screen reader). It is hidden when it is empty:

```text
Track t2 "Second" has no song; the album is saved without it. [plan_malformed:mgl.parse.bad_chord]
Track t2: BASS in section A (bars 1-4): bass_walking could not write it ([<code>] <reason>), so bass_root_fifth played [mgl.compile.engine_fallback]
```

Its closing sentence and its decision log say "not every track has a song" for `tracks_missing`. When the list is not empty, ` Not every song is as
its plan asks: see "Missing songs and warnings".` follows the closing sentence of before; when the record of the run cannot be read, ` The record of
the run cannot be read, so missing songs and warnings may not be shown.` follows.

## 4. What stays

Replies, songs, albums and run records without a mistake, a missing song and a warning are byte for byte as before, apart from the number of
part 3. No stored record is read differently.
