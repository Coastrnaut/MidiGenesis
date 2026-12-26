# Research: MG-4962

Read in the code and in the specs of MG-172, MG-4683 and MG-4855.

- **Finding**: `migrateProviderSettings` runs at every start, whatever the version of the file. So a key that stays is looked at again without a new mechanism.
- **Finding**: nothing reads the migration report except tests. Without the panel's line nobody would know.
- **Decision**: a usable key stays in the file when the store can't take it. **Rationale**: it was there before; removing it can destroy the only copy, and Claude
  keys are shown only once when they are made. **Alternatives considered**: remove it and tell the person (the key is lost all the same); ask the person in a
  window at the start (a question before the studio opens, for a rare case).
- **Decision**: a stored value that can't be read out counts as stored. **Rationale**: the lead's ruling for MG-4683, that a store's silence is never taken for "empty".
  **Alternatives considered**: overwrite it, as today (it may be readable again later).
- **Decision**: a stored value that isn't a usable key is treated like one that can't be read out. **Rationale**: the outside reader found that the only usable key
  was erased beside it. **Alternatives considered**: overwrite it (the studio can't know what it is, and the person can replace it in the panel).
- **Decision**: a value that can't be a Claude key is still removed. **Rationale**: it can't be used, and MG-172's rule against secrets in the file stays.
