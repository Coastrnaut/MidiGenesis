# Data model: MG-474 Task conflict view (read model; actions reuse existing records)

## ScopeOverlap
a, b (task keys, queue order a before b), wholeSong (both whole song), fromBar, toBar (shared bars; 0 when whole song),
tracks (shared tracks; empty = every track), text().

## PendingCandidate (internal)
record, task id, task key, role, items (footprint strings plus "note:<id>").

## ProposalConflict
a, b: {record, task key, role} (a's task before b's in queue order, then storage order); overlap (sorted items), text().

## RecordedConflict
task key, record, checked version, reasons (kind, detail).

## TaskConflictView
session, branch, overlaps, conflicts, recorded, notes, text().

## ConflictAction
compare | rebase | reject (exactly three).
