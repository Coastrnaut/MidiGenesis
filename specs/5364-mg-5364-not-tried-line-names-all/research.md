# Research: The not-tried line names every grammar item

## R1. Where the list comes from

- **Decision**: a fixed list in the code; the test derives the same list from the rules of docs/mgl/grammar.md.
- **Rationale**: the program can't read the page at run time, and a test that reads it fails when the page gets a new setting.
- **Alternatives considered**: extending the keyword table (it says "reserved keywords", and ENDING isn't one); exporting the list from the parser (no such
  list exists there).

## R2. How the test reads the rules

- **Decision**: the rules `sitem`, `level`, `kitem` and `oitem` are read choice by choice: the first quoted word behind the `=` and behind each `|` that stands
  outside quotes and brackets. `INTENSITY n [ POLYPHONY n ]` also gives the word inside its bracket. For the song statements, each rule line under
  "## Header and global statements" gives its first quoted word.
- **Rationale**: words such as TO, BEAT or HIT stand inside brackets or behind the first word and so aren't taken for settings.
- **Alternatives considered**: a second fixed list in the test (it would repeat the fault).

## R3. PARAMs without an engine value

- **Decision**: a PARAM is named when the engine that applies to it (the IN block's own, else the track's) doesn't have it.
- **Rationale**: this is the same question that decides today whether a PARAM is tried, so tried and named can't overlap. The plan check lets only
  `density_mode` and `energy_entry` through on a track, and only `density_mode` in an IN block; any other unknown name is an error.
- **Alternatives considered**: naming both always (wrong for a plan that has neither).

## R4. The end of the ramp

- **Decision**: one more number, 0 to 1, right behind the section's ENERGY.
- **Rationale**: it has the same range and meaning as the start.
- **Alternatives considered**: naming "ENERGY TO" as not tried (less useful, and not in W6).
