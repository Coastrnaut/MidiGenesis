# Research: MG-4279

- **Decision**: one check with a reason. **Rationale**: ten places ask the check; a second check would have to be added to each of them
  and could be forgotten in one. **Alternatives**: a second yes/no check for "Local only"; or treating "Local only" as Offline with the
  words of Offline (rejected: the person would read that networking is off, which is not what they chose).
- **Decision**: the code `net.local_only`. **Rationale**: src/qt/netpolicy.cpp gives it to every other remote provider in this mode.
- **Decision**: Claude Code counts as remote. **Rationale**: the program runs on this computer but sends the text to Anthropic.
- **Found**: src/gui/ai_connection.cpp (`useLocalOffer`) stores "Local only" when a model on this computer is accepted and the mode is
  Offline or not stored. Kept as it is; see the clarification in spec.md.
