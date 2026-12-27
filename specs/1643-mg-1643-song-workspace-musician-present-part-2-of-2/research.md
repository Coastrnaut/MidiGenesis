# Research: MG-1643

## R1 Last verified version (AC-1)
- Decision: walk the original's main history newest first; the first version whose `snapshotAt` succeeds and that has
  no `verifyGraph(true)` finding is the last verified version.
- Rationale: the same "verified" sense as restore and MG-1641.

## R2 Last branch (AC-2)
- Decision: song-wide view preference (scope `song`, key `last_branch`, value the branch id). Missing or unknown →
  main, message "No branch was recorded; main is open."; archived → main, message "<name> is archived; main is open.";
  found → "Opened on <name> (last viewed)."
- Rationale: view state already lives in view preferences (MG-404); MG-382 says switching writes no history.
- Alternative: a checkpoint field (history state; rejected).

## R3 Section move (AC-3)
- Decision: compare the section lists of the version and its first parent by (label, bars, type); when the second is
  the first with exactly one entry moved to another index, compute each section's tick offset; a version qualifies
  when every note whose start changed moved by exactly its section's offset and nothing else of it changed. The moved
  section is the one that left its place; the shifted neighbours are explained by it. The entry's summary is
  "Moved section '<label>' from bar <a> to bar <b> (<n> notes)" plus the usual summary of the remaining changes.
- Rationale: MG-437 move keeps note ids and shifts them; the diff (MG-383) shows each as a moved note.

## R4 Dropped notes (AC-4)
- Decision: in `replaceRegion`, record each `clash` skip as `DroppedNote{track, bar, beat, pitch, reason}` with reason
  "overlaps a kept note of the same pitch"; bar/beat from the composition's time map; collected per operation into the
  receipt in operation order.
- Finding outside scope: `src/ai/ai.cpp:1063` phrase regeneration keeps same-pitch overlaps instead of dropping them;
  not changed here (no drop happens there), reported to the lead.
