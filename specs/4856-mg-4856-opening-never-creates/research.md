# Research: MG-4856

## R1. Two ways or an option
- **Decision**: the studio's document has one function to open and one to create.
- **Rationale**: a caller must say which it means; forgetting an option would bring the fault back unseen.
- **Alternatives considered**: a "may create" option with a default. The old default was the fault.

## R2. Recognising a half-made song
- **Decision**: read the database and look for the song record. Every doubt counts as "a song", and the open's own checks decide.
- **Rationale**: refusing a real song would be worse than letting a strange file reach the next check.
- **Alternatives considered**: the file's size alone. A database with tables but without a song has about the size of a small song.

## R3. A journal beside the file
- **Decision**: a pair of file and journal up to 8 MB is copied to the temporary folder and read there; a larger one counts as a song.
- **Rationale**: reading the pair in place writes an index file beside the song. A creation that stopped halfway is small.
- **Alternatives considered**: ignoring the journal. After a crash the song record itself can still be only in the journal, so a finished song
  would be refused (plant p4).

## R4. When to ask
- **Decision**: before the question about unsaved changes, and again after the lock was taken.
- **Rationale**: nobody should discard work for a song that can't open; and a synchronising program can remove the file in between.
