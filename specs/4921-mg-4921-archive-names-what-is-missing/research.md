# Research: MG-4921

## Every limit of the archive export and import

| Limit | Value | Export today | Import / check today | From this feature on |
|---|---|---|---|---|
| versions with readable copies | 64, newest first | silent; `main` goes first | check says "whole song" | `main` first, the rest named |
| size of a readable copy | 16 MiB | not checked | check refuses the archive | left out and named |
| size of a list of notes that can be read back | 64 MiB | export fails, "cannot be read" | - | left out and named (above 16 MiB) |
| database | 4 GiB - 1 byte | not checked | import refuses | export refuses, named |
| one asset | 1 GiB | not checked | import refuses | export refuses, named |
| number of assets | 64 | refuses | - | unchanged |
| entries | 256 | fails in its own re-read | import refuses | export refuses, named |
| list of contents | 1 MiB | fails in its own re-read | import refuses | export refuses, named |
| list of the database | 64 MiB | refuses (`ws.backup.manifest`) | import refuses | unchanged |
| whole archive | 64 GiB | refuses (`ws.archive.too_large`) | import refuses | unchanged |
| compression of one entry | below 100 to 1 | keeps such an entry uncompressed | import refuses | unchanged |
| entry name | 240 bytes; asset name 100 | asset name refused | import refuses | unchanged |
| licence text, path | 300 bytes; 259 characters on Windows | refuses | - | unchanged |

## Decisions

- **Decision**: the export calls the import's own checks. **Rationale**: a second list of limits in the export would drift apart from the first again. **Alternatives**: a test that compares
  two lists (finds a new limit only when somebody adds it to the test).
- **Decision**: a size refusal has the code `ws.archive.too_large`. **Rationale**: the export uses it already for 64 GiB, with an exit code on both command lines.
- **Decision**: 64 stays. **Rationale**: 256 entries hold at most 94 versions beside 64 assets; a song can have more branches than that.
- **Decision**: a copy above the limit is dropped before its events are counted. **Rationale**: counting reads the list back, which fails above 64 MiB; that is the failure MG-4922 names.
- **Decision**: the list in the answer uses branch names. **Rationale**: a person knows no version ids; the JSON has both.
