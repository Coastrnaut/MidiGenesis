# Research: MG-4777

## R1. Is the finding right?

**Decision**: yes, by reading `deliverSong` as it was before this change. The index and the print store were read before the album was written and saved whole at the end, without a lock. The branch for the same MIDI returned before both.
**Also found**: the "delivered" event was missing after such a stop too, so the song stayed "ready" for good.

## R2. Lock and read again, or append only

**Decision**: lock, read, add, save whole.
**Rationale**: the print store is one JSON object and can't be appended to. The index must keep its line ends and may lack a last line end. One pattern serves both.
**Alternative**: the shared append of MG-4774 for the index (it writes `\n`, but an index may use `\r\n`).

## R3. Order

**Decision**: album files, delivery record, print, row, event. The order is as before. Each later step can be found missing and put back, because the album holds the MIDI.

## R4. What stays open

- A stop before the delivery record is written leaves a folder that is refused as foreign.
- A stop between the files of a later version leaves copies missing in the album folder.
- The stores this feature doesn't cover have second writers too: `events.log` (factory watch and re-plan), `progress.tsv` (interleaved runs) and the older result folder of the experiment monitor. They are listed for the lead.

## R5. New wording for the owner

- `put back what was missing: print, index row, delivered event`
- `another delivery is using FILE; deliver the song again`
- `the lock for FILE could not be made on this computer; nothing was written to it`
