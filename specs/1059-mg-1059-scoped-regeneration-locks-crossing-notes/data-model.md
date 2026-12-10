# Data model: MG-1059

## RegenSpec (unchanged fields)
tracks (StableId list), startBar, endBar (0-based, [start, end)), seed, strategy (empty = resolve per track).

## RegenScope
- tracks: StableId list (sorted, unique) - the selected tracks.
- begin, end: Tick, begin = barToTick(startBar), end = barToTick(endBar); begin < end.

## ResolvedStrategy
- track: StableId; id: strategy id; origin: `explicit` | `recorded` | `role_default`.

## RegenReport
- notesRemoved, notesAdded, shortenedForCollision, leftOutForCollision, clippedAtEnd: counts (>= 0).
- strategies: ResolvedStrategy per selected track (request order).
- eventHash: canonicalEventHash of the result over the selected tracks.
- scope: RegenScope. log: one line per track ("regenerated <name> bars a-b with <id> (<origin text>)").

## ScopedProposal
- baseToken: text of the revision token the base came from (may be empty for in-memory use).
- base, result: Composition. scope: RegenScope (any tick range; MG-1070 uses non-bar ranges).
- report: RegenReport (counts zero for non-regeneration results). extraProtected: StableId list.

## Protected note (derived)
Note on a selected track that is outside [begin, end) by onset, locked, overlapping a covering region lock with the
notes kind, or overlapping a locked section region.

## Refusal codes
regen.bad_region, regen.no_tracks, regen.no_track, regen.locked, regen.unknown_strategy,
regen.unknown_stored_strategy, regen.lock_violation, regen.outside_scope; acceptance: ws.service.stale,
ws.service.out_of_scope (service codes, unchanged).
