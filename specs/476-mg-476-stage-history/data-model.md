# Data model: MG-476 Stage history (read model only)

## StageStatus
completed | current | skipped | not reached.

## StageRow
stage (plan .. done), status, started (optional time and actor), completed (optional time and actor; for skipped: the
time of the jump).

## TimelineKind
created | stage | mode | status | decision | checkpoint | other.

## TimelineEntry
time (recorded), kind, eventKind (stored kind), actor (stored; "" when the record has none), detail (from the payload,
e.g. "foundation -> sections", "plan approve: plan ok", "checkpoint stage of version rev_..."), event id.

## StageHistory
session, branch, created (time), stages (7, in order), entries (time order, stored order on ties), notes, text().
