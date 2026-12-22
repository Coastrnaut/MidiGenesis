# Research: MG-2824

## R1 Byte comparison
- Decision: compare the full standard output of each form, only `\r\n` normalised (the run helper of MG-1137's tests).
- Rationale: AC-2 asks byte for byte; stderr carries no result and is not compared.

## R2 Compatibility assertion
- Decision: the song route has no `album_run` member (JSON TYPE lookup errors) and no album_stop record; the album route
  has album_run true, one album_stop and no run_end; the catalogue lists both selectors and requires neither.
- Alternatives: comparing against a golden file (would freeze unrelated log details).
