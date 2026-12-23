# Research: MG-4285

## R1: is the fault real? (main 8e4407646f, by reading)

- `src/mcp/tool_registry.cpp:283` replaces every late answer with `mcp.tool.timeout`, after the tool has finished.
- `src/mcp/tools/evolution_tools.cpp:454` ends the search with "deadline" when the time is over, and the lines from 530 on then store the best
  versions. So a search that ends at the deadline is always late, and its answer is always replaced.

## R2: which way?

- **Decision**: the tool's own answer is sent when the tool can store.
- **Rationale**: the answer already names the stored candidates. Nothing new has to be written for each tool.
- **Alternatives considered**: (a) undo the stored work after a late finish: loses a good result, and not every tool can be undone. (b) add the
  ids to the timeout refusal: every tool would have to report its ids in one more way. (c) a longer time limit: the search uses any limit up.

## R3: no time left at the start

- **Decision**: a storing tool does not run, and the refusal says that nothing was stored.
- **Rationale**: an existing rule (MG-199) says that a used-up limit answers `mcp.tool.timeout`. For a storing tool this is only honest if it did
  not run.

## R4: late refusals

- **Decision**: they are sent as they are.
- **Rationale**: a refusal after a partial save says what was kept. `melody.harmonize` already checks the clock before it stores and says so.

## R5: the public page

- `docs/mcp/README.md` describes the old behaviour in four places (Calls, `evolve.search`, order of checks, the table of bounds); they change
  with this feature.

## R6: the wider request (2026-12-23): how does the server learn what was stored?

- **Decision**: compare. Before a storing tool runs, the server notes the ids in the session, the head of each branch of the song and the ids of the song's kept
  candidates. When the
  answer is lost, it looks again and names the difference.
- **Rationale**: one place for all 23 tools; it also covers an unexpected error in the middle of a tool, and a draft of a whole song that fails
  after its first stage. A tool that stores and removes again leaves no difference, so nothing wrong is claimed.
- **Alternatives considered**: (a) each tool reports what it stored: about 20 places, and a new tool can forget it. (b) take the ids from the
  lost answer: there is none after an unexpected error. (c) undo everything: see R2.

- `chart.patch` keeps its patch as an entry in the song's list of candidates, without a branch (reader OO, 2026-12-23). Only the entries' ids are
  read before each call, not the candidates themselves.

## R7: whose change is it?

- The person can work on the same workspace only when the server does not hold the write lock; with `--grant-propose` or `--grant-merge` the
  server holds it. So a difference is the tool's own. The wording "stored during this call" would stay true even without the lock.
- For `song.merge` and `song.promote` the tool's own refusals (moved, conflicts, wrong hash) leave no difference, so they do not change. They
  already say that nothing was written.

## R8: after the storing, by tool (read in the code)

- `src/mcp/tools/tool_support.h:191`: the size limit, used by every tool except those in `workspace_tools.cpp` and `mgl_tools.cpp`. Its advice
  "request a smaller page or range" makes the client call again.
- `src/mcp/tool_registry.cpp:293`: the check of the form, for all tools. Lists of changed parts are limited to 10,000 there.
- `src/mcp/tools/song_workspace_tools.cpp:313` and `src/workspace/document_bridge.cpp:126`: a stored merge whose version cannot be read back is
  answered with the read error alone. A store can also report a failed save that was stored (MG-563); the refusal then says only that it failed.
- `src/mcp/workspace.cpp`: `workspace.create_song` and `workspace.commit_song` read the song again after storing it.
- `src/orchestration/full_song_workflow.cpp:718` to :788: each stage is stored before the next one can fail.
- `src/mcp/workspace.cpp:187`: opening an open project again gives the same project. So `workspace.open_project` may go on saying "retry".
