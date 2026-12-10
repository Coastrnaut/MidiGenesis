# Research: MG-1055

## R1 Matching a dangling note-on to the closed note
- **Decision**: the import report gives SMF track index and start tick only; match composition notes that start at
  that tick and end at the composition's latest end on that note's track (the import closes at the SMF track end);
  exactly one match gives the note id, otherwise locate by tick without ids (FR-001 edge case).
- **Rationale**: avoids editing src/midi/smf.cpp (MG-1038's file, S12).
- **Alternatives**: add the pitch to the warning `value` (rejected: S12 owner is MG-1038).

## R2 Repair preview of a hanging note
- **Decision**: proposed end = the next onset of the same pitch in the same track after the start, else start + one
  beat at the start's bar; stored as `repair {kind: "set_end", note_id, end_tick, text}` in the finding's extra JSON.
- **Rationale**: minimal change; MG-1057 applies it.

## R3 Register clash measure
- **Decision**: per section (declared sections, else whole song), per pair of pitched tracks (track index order): walk
  the merged boundaries of both tracks' sounding intervals inside the section; on co-sounding spans collect each
  track's min/max sounding pitch; overlap = min(hiA, hiB) - max(loA, loB); report when overlap >= 7 and co-sounding
  ticks >= 25% of section ticks.
- **Rationale**: clarification Q3; deterministic integer arithmetic; share as a rounded 6-decimal number.

## R4 Selection filter
- **Decision**: notes selection: findings whose note ids intersect; track: finding.track equals the active track's
  index or the clash partner; range: tick spans intersect (half-open); nothing: all. Hard first, then MG-1054 order.

## R5 CLI flag plumbing
- **Decision**: `midigenesis adherence` keeps its own loader but also keeps the ImportReport for `.mid`; with
  `--findings` the output object gets member `findings`; repeated flag → usage exit 2. `studio adherence` takes a
  boolean `findings` param (`--findings` maps to true in the studio argument parser) and builds the request from the
  brief targets (key, tempo, metre, sections).
