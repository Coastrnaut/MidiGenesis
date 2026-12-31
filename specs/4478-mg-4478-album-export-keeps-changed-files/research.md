# Research: MG-4478

## R1 What counts as changed
- Decision: content, by SHA-256 against the last export manifest's `files[]`; unlisted, or no manifest, counts as changed.
- Rationale: the ledger's plant is "name only compared"; a missing record cannot prove a file is the export's.
- Consequence: after MG-1282's "manifest not saved, old one removed" case the next `--overwrite` names every album file;
  the person replaces them with `--replace-changed` (contract).
- Alternatives: compare with the bundle about to be written; rejected as less clear about what the person changed.

## R2 How the person names files
- Decision: one string parameter, comma-separated names (album file names are slugs without commas), CLI flag
  `--replace-changed`.
- Alternatives: an array parameter (the flag parser takes strings); `--force` (replaces every change unseen; rejected).

## R3 Shared rule
- Decision: MG-4915's `notAsWritten`, filtered to the planned names (FR-005).
