# Data model: MG-4887 (session memory only)

| Item | Field | Meaning |
|---|---|---|
| Open project | `fileHash` | SHA-256 of the file's bytes as last read; empty for a project without a file |
| Candidate | `madeFrom` | the earlier state of the project it comes from; empty = the state that is open now; a candidate made from a candidate takes it over |
| Song state | `planMatches`, `notesText` | the plan gives the song; else the exact notes as MGL |

State of an open file at a call: same / layout only (= same) / different / unusable / gone / private.
