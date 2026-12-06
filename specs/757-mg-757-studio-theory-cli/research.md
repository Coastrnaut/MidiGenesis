# Research: MG-757

- Decision: one command group in the R6-061 table. Rationale: owner requirement 4; experiments use one table.
  Alternative rejected: legacy `midigenesis theory` commands.
- Decision: equality checked against an mg_core oracle on the same project file. Rationale: the CLI and the oracle read
  identical bytes, so a mismatch can only come from the wrapper. Alternative rejected: goldens written by the CLI
  itself (circular).
- Decision: projects compiled from the MGL songs with seed 1 (as the seam CLI test). Alternative: SMF export (loses the
  chord map and sections the cadence checker reads).
- Decision: export states `not_carried` fields instead of inventing chords or keys from an SMF.
