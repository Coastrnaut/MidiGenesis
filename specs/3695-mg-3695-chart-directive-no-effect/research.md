# Research: MG-3695

## R1. Where the warning comes from

- **Decision**: the reader emits it through `say()`, and the code table maps the wording. This is how every reader
  diagnostic gets its code (MG-3593). The wording begins `warning: ` (not `note: `), so that the generic
  `note: ` → `chart.note.other` rule cannot catch it.
- **Alternatives considered**: a post-check pass over the statements. Rejected, because the reader already knows the
  version and the line.

## R2. Only lines that read cleanly

- **Decision**: in `doSound`, the warning is said after every value check. `bad()` raises an error first for a bad line,
  so an erroneous line never reaches it. PROGRAM has no value checks.

## R3. The rules version

- **Decision**: CHART 3 moves to `mgchart-check/6`. The rule in chart_codes.cpp's header says a code change is a new
  check rules version. CHART 1 and CHART 2 never produce the code, so their ids are unchanged.
- **Consequence**: the MG-3620 FR-19 literal (`/5`) is superseded for CHART 3. The test compares with the constant, not
  with the literal.

## R4. The scope of "no MIDI effect"

- **Decision**: header.sound and pattern.program, the two accepted entries whose reference Effect is "none". take.overlap
  and other.unknown are refused lines that are never accepted.
