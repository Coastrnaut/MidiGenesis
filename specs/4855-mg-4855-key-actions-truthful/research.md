# Research: MG-4855

- **Decision**: refuse to connect when the store can't be read. **Rationale**: the lead's ruling that a key is never deleted because the store couldn't be read.
  **Alternatives**: go on and leave the key in place on failure (a first replacement would already have lost the earlier key).
- **Decision**: the undoing returns one status with a text. **Rationale**: one caller, which only shows it. **Alternatives**: a list of codes (no reader needs it).
- **Decision**: no second try. **Rationale**: a store that refuses usually refuses again at once; the person needs to know now.
- **Decision**: ask the store after a reported failure. **Rationale**: otherwise the message could claim a loss that didn't happen.
- **Finding**: `ConsentStore::grant` returns nothing and records its failure in `lastError()`; the connection never looked at it.
- **Finding**: `readClaudeKey` is the one place that turns "couldn't read" into "no key is stored"; all four texts come from it.
