# Research: A lineage record holds the hash of the file it names

- **Fault, reproduced by research on the gated build** (R297): the list [notes.txt] gives the path of the notes with the hash of result.json; of the list [result.json, notes.txt] one entry is lost.
- **Decision**: `r6:result/<path>` for other files. **Rationale**: two files of one run need two names, and the names in existing records must not change. **Alternatives considered**: the path for all files (changes every record).
- **Decision**: a run is recorded once. **Rationale**: twice the same relation says nothing more and makes `lineage query` repeat it. **Alternatives considered**: repeat, as before the change.
- **Records in the repository**: the one table list (`tests/r6/paper/lineage/fixtures/tables.json`) names result.json files only. No wrong record was found there. Records in run folders outside the repository were not read.
