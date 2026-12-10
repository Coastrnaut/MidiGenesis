# Research: MG-1113

## R1 Wave cut
- Decision: waves by area, largest first (research register, rounds data, lab reference, songs/cycles/tool data,
  public references); sub-waves by sub-folder so each is at most 3 h.
- Rationale: cycle-time rule 7; areas have disjoint readers, so waves are independent.
- Alternatives: one big move (rejected: un-gateable, high merge risk).

## R2 Reader discovery
- Decision: union of `git grep` on the path (and on its folder prefix when paths are built) and the MG-1018 read trace.
- Rationale: grep misses run-time-built paths; the trace misses readers not exercised by tests.

## R3 Resource home
- Decision: the reader's own data folder (`tools/<tool>/data/`), `tests/fixtures/` or `tests/resources/` for test-only
  readers, and the product's existing resource lookup for run-time data.
- Rationale: R8F44-AC02: a moved file must sit with a named machine reader.
- Alternatives: one `resources/` tree for all (rejected: loses the reader-file link).

## R4 Prose read by code
- Decision: whole-file move when the reader needs the whole file; byte-identical extract otherwise, plus a manual
  queue row (path, commit, MG-1100 volume).
- Rationale: owner answer 4: machine-read text becomes a resource, human prose merges into the manual.
