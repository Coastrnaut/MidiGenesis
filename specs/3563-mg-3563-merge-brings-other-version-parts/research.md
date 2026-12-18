# Research: A merge brings the other version's song-wide parts

## Take, offer or name

- **Decision**: take tempo, key and motifs under the three-way rule; never take metre or region locks; name every part not taken.
- **Rationale**: tempo and key do not move any note (notes are placed in ticks); a motif definition changes no note. A metre change moves bar lines, so bar-based sections and records of the current version would shift. A region lock can only change by the person's own lock change: the service refuses any other version whose locks differ (`ws.service.locked`, "lock changes need kind lock_change"), so taking one would make the whole merge fail.
- **Alternatives considered**: questions in the window for these parts (new conflict kinds in every front end and in the conflict resolution; larger than the acceptance needs, left for later); taking the metre when the current version changed no bar (a hidden rule that is hard to explain).

## Locked music

- **Decision**: try the tempo and the key on a copy of the merged song and take each only when `orch::lockViolations` is empty and `orch::checkHeardAsBefore` passes against the current version; otherwise name it `locked`.
- **Rationale**: the same rules decide the save (MG-3558, MG-3561), so a taken part never makes the commit fail.

## Scope

- **Decision**: tempo and key only for a whole-song merge; motifs in every scope.
- **Rationale**: a merge of one track or a bar range is a choice of part of the song; a song-wide tempo or key is outside it.

## Engine records

- **Decision**: name `engine_record:<track>` when a track of the merged song exists in the other version with a record, the merged song has none, and the track header or one of its notes was taken from the other version (in `applied`).
- **Rationale**: the merge already computes records from both versions (MG-2232, MG-3557); only a lost record is a silent drop.

## Promotion and selective acceptance

- **Decision**: the same rules (they use the same merge). Selective acceptance reads only `note:` items of `applied`; the new `tempo`, `key` and `motif:` items do not disturb it.

## Chart path and Music lane

- **Decision**: no effect: chart commands and the Music lane never merge workspace versions (searched `src/mgl/chart*`, `scripts/experiments`; only the old frozen E08 experiment calls `branch merge`).
