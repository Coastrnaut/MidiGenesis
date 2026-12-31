# Research: MG-4880

## R1 Close the gap between check and replace
- Decision: move aside first, check the moved file, place without replacing.
- Rationale: the name is the shared resource; a no-replace placement can never overwrite a file that appeared after the
  check, on every platform.
- Alternatives: `ReplaceFileW` with a backup (rejected: replaces whatever is at the name); a longer-held handle
  (rejected: Windows needs the target closed for the rename, POSIX has no mandatory locks).

## R2 What happens to this run's bytes on a refusal
- Decision: removed; the caller reloads and retries (as for today's stale refusal).
