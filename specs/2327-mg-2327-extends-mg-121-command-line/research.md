# Research: MG-2327

## R1 Where the examples come from
- Decision: docs/guides/troubleshooting.md exit table rows 4 and 6; behaviour in src/cli/main.cpp (`validate` reads the
  file as SMF: missing MThd gives midi.bad_header and exit 4; `cmdBatch` returns 4 for a non-batch config and 6 when an
  item failed).
- Alternatives: asserting docs/cli/README.md's exit table instead (it has no worked examples).

## R2 Failing item
- Decision: preset "nope" (composeSong refuses an unknown preset); offline and fast.

## R3 Table check
- Decision: key phrases on the `| 4 |` and `| 6 |` rows.
