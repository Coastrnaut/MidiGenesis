# Research: RP-237

## D1 Record list
- Decision: RP-189 classes dated-record, frozen, registered and parked, limited to files still tracked now.
- Rationale: RP-189 already classed every docs/lab file; one source for RP-233..237.

## D2 Reader search
- Decision: a reader is a tracked text file containing the record's full path as plain text; TSV listings and the
  cleanup inventories are not readers. Readers are grouped by area: docs, engineering docs, code, specs, ledgers,
  manifests (file names with sha256, manifest, frozen or preregistration).
- Rationale: full paths are what a move breaks for sure. Relative links are caught by the recount at move time.
- Alternatives: file-name-only search (rejected: many common names such as README.md would match everywhere).

## D3 Verdict rule
- Decision: "stays" if any of: registration path, frozen class, allow-list registration or hash-pin, named by a
  manifest, code reader, spec reader, ledger reader, parked. Otherwise "blocked: engineering doc readers" if an
  engineering doc reads it, else "can move".
- Rationale: matches the allocation acceptance (0 registration, frozen.json-named or hash-pinned moved) plus the
  standing rules (gated specs not edited, ledger evidence paths kept, parked docs kept).

## D4 Destination
- Decision: `docs/lab/history/` plus the path below `docs/lab/`.
- Rationale: no collisions; re-pointing a reader is adding one folder name; the README explains it.
