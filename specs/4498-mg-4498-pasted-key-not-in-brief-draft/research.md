# Research

- **Decision**: check in the panel, before the draft is handed over. **Rationale**: the checkpoint store is shared by all drafts and doesn't know which text is a brief; the other two writers of this draft
  (`saveForDispatch`, `storeNewSongDrafts`) check already with `validateBrief`. **Alternative**: refuse in the store for every draft; that could stop the saving of other work.
- **Decision**: one rule for "looks like a key". **Rationale**: the panel must not keep what planning refuses. **Alternative**: a wider rule for other providers' keys; it would have to come to planning too.
- **Decision**: guard the one function that writes the New song draft (`keepDraft`), not its six callers. **Rationale**: a new caller can't forget it. **Alternative**: a check in `quickStartToText`; it has no way to say no, and tests
  and the loader use it.
- **Decision** (ruling 371): take only the key out at the first reading, with the mark in its place. **Rationale**: the key must leave the disk, and the person's words must not be lost. The cut takes the whole run of key characters, so
  no part of the key stays. **Alternatives**: remove the whole draft (words are lost when the window is only closed); leave it until the person presses Next (the key stays when the window is only closed).
- **Decision**: refuse a title with a key. **Rationale**: it names the song and its folder. **Alternative**: keep the title out of the draft only; the key would then become a folder name.
