# Data model: MG-4154

## Track (mg.album/1, album.h)

| Field | Meaning | Change |
|-------|---------|--------|
| key, tempo, energy | planned values of the slot | kept by add-track when the slot was planned |
| branch | the song branch | unchanged |
| song (optional) | SongValues read when the song was added | new; written only when present |

## SongValues

| Field | Type | Rule |
|-------|------|------|
| key | string | an album key (parseAlbumKey); the song's KEY line |
| tempo | int | 20..300; first TEMPO line (or the score's tempo at tick 0 for --song) |
| energy | number | 0..1; plan energy estimate (0.5 when none) |
| revision | string | "rev_..." of the song version the values were read from |

Validation: `song` only on a track with a branch (ws.album.track otherwise).

## PlanEntry (output only)

| Field | Value |
|-------|-------|
| track | id |
| planned | {key, tempo, energy} or "unknown" (filled slot without `song`) |
| song | {key, tempo, energy} or absent (no song yet) |
| song_version | revision or "unknown" |
| current_version | head revision of the branch (stage only; absent when no song) |
| differs | list of "key" and/or "tempo" where planned and song differ; empty when planned is unknown |

## State transitions

planned slot (no branch) → add-track → filled slot (branch, `song` with revision); new slot via add-track → planned =
song values, `song` set. Old filled slot (branch, no `song`) stays as stored.
