# Research: MG-3810

- **Decision**: a sealed-only refusal beside the sealed-or-paid one. **Rationale**: the ruling is narrow and names
  sealed entries; paid entries of an old revision are not this feature. **Alternatives**: call the existing function
  (would also refuse paid entries, a wider change than the ruling).
- **Decision**: read the three files a prereg's lock covers, as text. **Rationale**: the prereg has no machine-readable
  entry field (23 fields, none of them an entry id), and these files are all that the freeze covers.
  **Alternatives**: a required "Entry" field (would break every frozen prereg); refuse any mention of the id (refuses an
  unrelated prereg that compares itself with E43, which the acceptance forbids).
- **Decision**: hand-written word matching, no regular expression. **Rationale**: ids are plain words, and the owner
  wants no regex knowledge needed to follow the tools.
- **Decision**: the guard for a prereg stands before the lock check. **Rationale**: a sealed prereg must not be
  reported as merely "not frozen", which invites freezing it.
- **Decision**: extra runner arguments are read too. **Rationale**: they are passed to both sides unchanged, so without
  it `--runner-arg` would be a way around the entry check.
- **Finding**: `equiv run` uses the list of the current tree, never that of the old revision, which has none.
- **Finding**: the committed tree has no `docs/lab/experiments` folder with a real prereg, so no real file changes state.
