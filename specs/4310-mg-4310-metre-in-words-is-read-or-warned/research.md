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

Added 2026-12-26:

- **Decision**: an upper number of 1 needs "time", "metre", "meter" or "signature" (MG-5030). **Rationale**: research's R309 heard "1/16 synth
  line" as 8 seconds in 1/16; a longer list of note words would miss the next one ("1/4 kick"). **Alternative**: more note words.
- **Decision**: brief files without a reading number stay as they are; the note names the waltz. **Rationale**: old requests are never read
  again (MG-3948). **Alternative**: read "waltz" also under reading 1; a stored song would change on replay.
- **Decision**: a refused waltz is no open row. **Rationale**: the wish is met by the style's own metre, which the editor shows.
- **Decision**: "a, an, the, any, in" and one describing word may stand between the refusal and "waltz", an instrument may not.
  **Rationale**: "not a slow waltz" refuses it, "no drums in waltz time" doesn't.
