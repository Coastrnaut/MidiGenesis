# Research: MG-4287

Read on 240aa7fc49. The red tests are to prove each finding by a run before the fix.

## R1 Which of the reported places are real?

| Place | Read in (240aa7fc49) | Limits | Song's cost record | Finding |
|---|---|---|---|---|
| Models panel, Test connection | `src/gui/panels.cpp:941` | none | none | real. The address is on this computer or an approved local-network server (research R161, `src/gui/panels.cpp:1025-1031`); a non-loopback endpoint is billable |
| Provider studio, Check status | `src/gui/provider_studio.cpp:941` | yes, kept over all checks | none | real, a paid request |
| Provider studio, batch | `src/gui/provider_studio.cpp:550`, `:590` | yes, at the highest possible cost | none; its own record in the song's folder, written before sending | real as a gap in the cost view, which does not name it |
| Composer session | `src/gui/mainwindow.cpp:518` | yes, but a new count at every run | yes | real, paid requests |

The Create page keeps its connection, and with it the count, over its runs (`src/gui/ai_connection.cpp:312`). Compose follows MG-4280.
The routes of Claude Code have their own usage guard and are not touched.

## R2 How do the panels reach the song's record?

- **Decision**: the window hands each panel one function that adds the entry to a request that is being prepared.
- **Rationale**: the window owns the open song and the period of the record. A panel without a window (tests) adds nothing.
- **Alternatives**: pass the document to both panels (they would know more than they need); build the requests in the window (moves
  two working functions).

## R3 The count of the Composer session

- **Decision**: one kept count per way (Claude, local model) in the window, as in MG-4280. A run starts from it, and when the session
  lets go of the run's provider the count is stored back.
- **Rationale**: the session lets go of the old provider before it asks for a new one, and it never asks while a run is active. So
  the count is complete when the next run starts.
- **Alternatives**: keep one provider for all runs (it would keep old settings, prices and song); share the count with Compose (changes
  what a limit means there).

## R4 The count of the connection test

- **Decision**: a kept count in the Models panel, with the limits read at every press.
- **Rationale**: the same rule as on the other pages: each page counts its own requests.

## R5 What is said when nothing was sent?

- **Decision**: the connection test says "Not contacted: ..." when the request stayed here. Both pages have one sentence for an entry
  that cannot be written.
- **Rationale**: "Connection failed" would blame the server. The existing words of the record's refusal name a table code, not what
  the person can do.

## R6 Batches

- **Decision**: a sentence in the cost view.
- **Rationale**: a batch is counted at its highest possible cost until its results are read, possibly days later and in another
  period; its own record already does this. A second entry would count it twice.

## R7 Neighbouring branches

- `fix/mg-4279-local-only-claude-code` and `feat/mg-4260-3939-one-answer-rule` touch some of these files. Checked with
  `git merge-tree` after the code is written.
