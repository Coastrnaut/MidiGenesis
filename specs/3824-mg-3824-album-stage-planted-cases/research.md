# Research: album stage planted cases

The cases come from RP-220 section 3 (named in MG-1161's contract); no outside source was needed.

- **Decision**: the pass case of every measure is the same clean album. **Rationale**: a fail case then differs from its pass case by
  the planted property only. **Alternative**: 14 separate albums; rejected, more files and no more information.
- **Decision**: one song is changed per fail case; A1 changes the order only. **Rationale**: the known place is one song, join or pair.
- **Decision**: A1 compares the title stored in the song with the title declared for its place. **Rationale**: a receipt has the
  declared id only, so version 1 of the record could not show two swapped songs; version 2 (MG-3823) can.
- **Decision**: A2 allows 0.01 beats per minute. **Rationale**: the song stores whole microseconds per beat, so 110 reads as 109.99991.
- **Decision**: the checker reads the record's text. **Rationale**: that is all a later study has.
- **Decision**: every case can be expressed, so the list of cases that cannot is empty. The check still refuses an entry without a reason.
