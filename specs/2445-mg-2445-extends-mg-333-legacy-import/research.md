# Research: MG-2445

## R1 Where to refuse
- Decision: in `readLegacy` (mg_core), which every import path calls before `cmdImport` touches the target.
- Rationale: the CLI already reads and validates every source before creating the target; a refusal there leaves
  nothing behind with no extra clean-up.
- Alternatives: refusing in `cmdImport` (CLI only; studio import would not inherit it); refusing at the blob store save
  (too late: the target already exists and must be removed).

## R2 How to detect the project file limit
- Decision: the project reader already returns `io.too_large` without parsing; map that code to `ws.import.too_large`.
- Rationale: no second size probe, no race between a stat and the read.
- Alternatives: a `file_size` check first (duplicates the reader's own limit).

## R3 How to detect the per-song limit
- Decision: compare the stored score text (the same text used for the score hash) with `kMaxBlobBytes`.
- Rationale: it is exactly the bytes the blob store would later refuse; no extra serialisation.
- Alternatives: estimate from note count (inexact).

## R4 Exit code
- Decision: validation exit 5 (clarification Q2), the class of `ws.blob.*`.
- Alternatives: I/O exit 3 (the passed MG-333 fall-through for unknown codes); rejected because the refusal is about
  content size, not an I/O failure.

## R5 Test construction
- Decision: a sparse 257 MiB file made by extending a small header (never parsed, removed at once), and a project under
  256 MiB whose song exceeds 64 MiB stored, built from notes with long motif ids (few JSON elements, under the
  element limit).
