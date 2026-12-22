# Research: MG-3329

- **Decision**: build the read-back from the same calls requestFrom (src/cli/main.cpp) makes. **Rationale**: the read-back must show what generation will use; a second reader could drift. **Alternatives**: read a composed song back (needs notes; the draft wants it before notes exist).
- **Decision**: edits are the existing flags `--tempo`, `--key`, `--meter`, `--bars`. **Rationale**: generation already honours them, so AC-3's "the plan uses the edit" holds with no new route. **Alternatives**: a new `--set field=value` flag (a second way to say the same thing, rejected).
- **Decision**: number words read only before a tempo unit. **Rationale**: "ninety people" must stay unread; the unit makes the reading safe. **Alternatives**: after "tempo" too (more false positives such as "tempo of one song"; deferred).
- **Decision**: no existing test prompt uses a number-word tempo (`git grep -iE "(twenty|thirty|forty|fifty|sixty|seventy|eighty|ninety|hundred)[ -]?(bpm|beats)"` over tests/ finds none), so no existing expectation changes.
- **Decision**: studio panel, MCP tool and `studio song create` read-back are a proposed split. **Rationale**: each needs its own surface entries (shell catalogue, MCP registry, song-create flow); the core read-back built here is what they would call.
- **Decision**: reuse the MG-886 number-word reader (`numberWordsAt`, src/composer/brief.cpp), exported unchanged in include/midigenesis/composer/brief.h. **Rationale**: one reading of number words for both brief routes. **Alternatives**: a second copy in src/ai (drift).
