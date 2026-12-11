# Research: MG-1170

## R1. Counts at this base
- 42 `cmake/*.cmake` files (top level only; `cmake/owner/` is not in scope of FR-001 as written).
- `cmake/gate.cmake` defines 28 `function(...)` and 5 `macro(...)`: the header lists all 33 names.
- Step scripts: longest are e29 and e63 at 120 lines, e31 and e57 at 119.

## R2. Header rule
- **Decision**: first non-blank lines (after an optional `#!` line) form a comment block (`#` lines or a Python module
  docstring) with at least one line that is not only the file name. Checked with plain string steps.

## R3. Work packets (RP-226)
- Now: WP1 (A, smf.py removal), WP2 (B, 5 regex sites in e02/e31/e63), WP3 (E, explicit input files in e11/e13/e48),
  WP4 (D, split or move counting in e10/e29/e52/e57).
- Deferred with rule and trigger: WP5 (R5/R10, post-runs feature), WP6 (R6), WP7 (new `studio corpus` forms now in
  MG-1083; corpus.py deletion after R7), WP8 (R9), WP9 (R8), WP10 (R4, owner).

## R4. Equivalence
- **Decision**: before editing each step script, run its entry test on dev inputs and keep `steps.json` and result
  files; after the edit the same files must be byte-identical. WP2 adds a planted-string table (normal, edge,
  malformed) compared old vs new. WP3 runs with the input present and absent.

## R5. Exempt list
- **Decision**: built by hand from tracked `*frozen.json` files, the registration list (`mg_ledger registration-paths`)
  and the running lanes' driver lists; `corpus.py` (R7) and `freeze.py` (R8) are on it.
