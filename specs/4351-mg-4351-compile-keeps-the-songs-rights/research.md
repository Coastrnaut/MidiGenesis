# Research: MG-4351

- **R1, one place or several.** Decision: the attach step of the workspace plus the compiles over an open song. Only the compiler isn't enough: it gets the old song only when that has
  a lock, and handing it over always would change what a plan without locks does (it would compile "over" the song). Only the attach step isn't enough either: a song without a folder and the
  composer's session don't pass through it before the person sees the result.
- **R2, why not widen `keepImportOrigin`.** It means "`to` holds notes of `from`", and it decides about the question before a send. The rights entries stay also when all notes are new. Two
  rules, two functions.
- **R3, replay.** `studio` replay compares the MIDI bytes of a stored plan compiled again with the song (`src/mgl/replay.cpp:93-95`). The entries aren't in the MIDI bytes today, so nothing changes.
  When MG-4332 writes the copyright line into them, the comparison must leave the line out or add it on both sides. That belongs to MG-4332; it is true there without this feature too.
- **R4, equal versions.** Resubmitting the same plan is still "nothing changed": the entries are the same on both sides. Today such a compile makes a new version just because the entries fall out.
- **R5, the AI mark.** The mark that an export can write (`--ai-provenance`) is computed from the versions of the song (`src/workspace/ai_provenance.cpp`), not from this entry. The entry holds
  what an imported file said about itself.
- **To check first when building**: which pinned files hold a song with one of the entries and an applied plan. The search found none in the tests' names; run the pinned hash tests once with the change.

Not reproduced: everything here was read in the code.
