# Research: MG-1498 phase step length

## R1 Where the setting lives
- Decision: an ordinary strategy parameter `step_bars` of `mp_phase_shift`.
- Rationale: strategy parameters are already validated by the registry, written as `PARAM name = value` in MGL, kept
  by the formatter and shown by the catalogue, so "the reopened song shows the setting" needs no new storage.
- Alternatives: song metadata key (not tied to the track, not validated); a new strategy id (duplicates the process).

## R2 Generalised rule
- Decision: offset(b) = floor(b / L) mod N; drift bar when b mod L = L - 1.
- Rationale: for L = 2 this is today's rule exactly (offset floor(b / 2), odd bars drift), so the default is
  byte-identical; the drift bar is the bar that leads into the next offset, as today.
- Alternatives: drift in the first bar of a group (changes default output); no drift bar for L > 2 (loses the audible
  transition the process is built on).

## R3 Range
- Decision: integer 1..16, default 2. 16 bars per step with N up to 16 slots is a 256-bar cycle, longer than any song
  section the engine budget allows in practice.

## R4 Test of "reopened"
- Decision: parse an MGL song declaring `PARAM step_bars = 3`, format it, parse the formatted text, compile both and
  compare the PARAM value and the generated notes.
