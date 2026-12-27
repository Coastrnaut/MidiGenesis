# Data model: MG-4262

**Text error** (in memory): line (0 when not known), code and message of the first error of the compiler or of the rules.

**Missing track** (reply and run record, only when there is one): `track` (id), `title`, `code` (why its run stopped, for example
`plan_malformed:mgl.syntax.chord`, else the outcome of its run). The list keeps the order of the album.

**Track warnings** (reply and run record, only for tracks with one): `track` (id), `warnings` (sentences with the code in front), and
`engine_swaps` (the shared list of MG-4274) when there is a swap.

States of a track in a run:

```text
not run -> produced (a song is on its branch) -> repaired (another branch replaces it, with its own warnings)
not run -> nothing produced -> missing: no branch in the album, "" in track_branches, listed in missing_tracks
```

A track that produced nothing in the first round and got a song by a later repair is not missing.
