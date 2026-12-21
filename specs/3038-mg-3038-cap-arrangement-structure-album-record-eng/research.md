# Research: MG-3038

- **Decision**: the album id is the workspace id. **Rationale**: a workspace has one album, the stored album events already name that id as their subject,
  and no stored record has to change. **Alternatives**: a new id in the album (schema change, and old albums would have none); the revision token (changes
  with every edit).
- **Decision**: a branch belongs to a track when the current album revision names it. **Rationale**: the album says which attempt counts.
- **Decision**: fields are added only when there is an album. **Rationale**: byte-identical outputs otherwise.
- **Decision**: the check reads the same functions the commands use and compares the ids as shown. **Rationale**: a place that stops showing the id is then
  reported. **Alternatives**: comparing stored values only (would not notice a missing display).
- **Limit**: the decision records of a run stay as they are (they must be byte-identical across reruns, MG-1111); the id is added when the history is shown.
