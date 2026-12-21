# Research: MG-3487

## R1 Where the old rule is kept
- **Decision**: a switch on the generation context, set by the plan compile for sound rules 1.
- **Rationale**: it also reaches an arpeggio that runs as the fallback of another engine, and adds no strategy
  parameter, so parameter contracts and tool schemas stay as they are.
- **Alternatives considered**: a `rules` parameter as in the drum engines (fallback engines drop parameters of the
  requested engine, and every parameter table changes); no old rule at all as in MG-1108 (a saved song would change).

## R2 How an old song is recognised
- **Decision**: mark new songs, treat unmarked songs as old.
- **Rationale**: old songs cannot be changed; songs that the rule does not touch need no mark and keep their bytes.
- **Alternatives considered**: the stored build version (its text is equal for builds before and after the change).

## R3 Plan file with a recording
- **Decision**: try rules 2, then rules 1, and name rules 1 when they match.
- **Rationale**: a file has no mark; without the second try a correct old recording would look broken.

## R4 Which third
- **Decision**: minor only when the scale has a minor and no major third (as the swell of MG-1108: major first).
