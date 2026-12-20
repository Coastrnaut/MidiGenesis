# Research: Fresh isolated workspace per study cell (MG-1764)

## Where the cell workspace lives

- Decision: keep `work/<cell id>/` under the run folder (already excluded from the output-escape scan), add `cache/` inside.
- Rationale: the run folder is the only place the runner writes; `filesOutside` already skips `work/`.
- Alternatives considered: a temporary folder outside the run (harder to inspect after a kill, and no stronger: an
  in-process operation can read any path either way).

## Listing hash

- Decision: sha256 over LF-terminated lines `<relative path>\t<dir|bytes>\t<sha256 or ->`, sorted by byte order, of
  every entry below the cell folder; a fresh folder lists one line `cache\tdir\t-`.
- Rationale: text anyone can recompute; it changes if any leftover file or folder is present.
- Alternatives considered: hashing only file names (misses changed bytes); the MG-1044 integrity listing (a run-level
  listing, not a cell's).

## Stale folders

- Decision: remove `work/<cell id>/` before the cell; if it still exists, the cell fails with `evidence.kit.cell_workspace`.
- Rationale: a resumed cell must not see the killed attempt's partial files.
- Alternatives considered: refuse the whole resume (blocks every other cell for one leftover).

## Receipt check

- Decision: in replay, each recorded response document's `attempt_id` must equal the cell id and its `seq` the cited
  sequence; otherwise `refused: receipt of another cell <file>` / `refused: receipt sequence <file>`.
- Rationale: the attempt id encodes definition, brief, seed and arm, so a matching id is the same cell and arm; the
  response document already records both fields (mg.kit.response/1), so no format change is needed.
- Alternatives considered: adding an arm field to responses (changes recorded bytes; redundant with the attempt id).

## "Unreadable" earlier candidates

- Decision: guaranteed by construction (fresh empty folder and cache per cell, previous cell folder removed, the context
  names only the cell's own paths) and proven by a planted operation that lists what it can see in its workspace and cache.
- Rationale: the runner cannot intercept file reads of an in-process operation; the shipped operations read only their
  inputs and workspace.
- Alternatives considered: sandboxing each cell in a child process (out of scope; MG-1043 child operations already run in
  their own folder).
