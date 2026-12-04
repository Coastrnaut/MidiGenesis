# Data model: MG-655

## DeclaredScope (request field, not stored)
| Field | Type | Rule |
|-------|------|------|
| tracks | list of stable track ids | <= 256, unique, each present in the version before or after; empty = every track |
| begin, end | optional tick | both or neither; 0 <= begin < end |

In scope: a note version on a declared track whose start lies in [begin, end) (any start when no range).

## Locked section span (derived)
From each locked section with startBar >= 0, bars > 0 and no overflow: [barToTick(startBar), barToTick(startBar + bars)),
every track. A note is protected when [start, start + max(duration, 1)) overlaps the span.

## StagedMerge.droppedNotes (new field)
Sorted unique note ids whose incoming change was not taken because the note is locked in the target (conflict reason
`locked`).

## Diagnostic codes
| Code | When |
|------|------|
| ws.service.locked (existing) | a commit changes protected material; message names `section:<label>` and note ids |
| ws.service.scope (new) | malformed declared scope |
| ws.service.out_of_scope (new) | a commit changes notes outside its declared scope |
| ws.merge.out_of_scope (new) | a staged merge result changes notes outside its merge scope |
