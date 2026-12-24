# Research: MG-4310

Read in this version (420db9ac30); nothing was run.

- **Decision**: a new reading number. **Rationale**: include/midigenesis/ai/ai.h:227-235 states that a stored request is read as it was
  made. **Alternative**: words under reading 3; stored songs with "three-four" in the text would change on replay.
- **Decision**: 4 is stored only when it matters. **Rationale**: `markNewBrief` (src/composer/brief.cpp:116) stores the newest number for
  every text that reading 1 reads differently; all those new files would change without a musical reason.
- **Decision**: the space form needs "in" before or "time"/"metre" after. **Rationale**: "three four-bar phrases" and "two four ..." are
  counts. **Alternative**: every pair of number words; it gives false metres.
- **Decision**: the line goes to `conflicts`. **Rationale**: `generate` prints them (src/cli/main.cpp:807) and `compose` lists them.
- "In the metre of" and other wordings stay unread; FR-005 names them because the word "metre" stands there.
