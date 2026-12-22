# Research: MG-2445

## R1 Where to refuse
- Decision: in `readLegacy` (mg_core), which the command calls before creating the target.
- Rationale: one place for every import path; the command already stops before the folder on any read error.
- Alternatives: in the command (would miss the studio and other callers; touches the shared CLI), rejected.

## R2 What size is checked
- Decision: the stored score text (`toJson(score).dump()`), compared with `kMaxBlobBytes` ("larger than").
- Rationale: the blob store refuses exactly this size (ws.blob.too_large), so the early check refuses exactly what the save
  would refuse.

## R3 Exit status
- Decision: 3 (io) through the existing default mapping (spec Clarifications); no change to the exit table.

## R4 Testing the file limit
- Decision: extend a file to 257 MiB (resize) in the temp folder; the reader checks the size before reading.
- Alternatives: a test seam for the limit (product change for a test), rejected.
