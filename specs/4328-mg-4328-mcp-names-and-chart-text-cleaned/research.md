# Research: MCP tools give names and chart text only cleaned and with the right to read (MG-4328)

Read on 2026-12-23 at base 02ccc5a8ff. Nothing was run; every fault is "read, not reproduced". Task T001 reproduces them first.

## 1. A right that depends on the call

A tool has one fixed list of rights (`include/midigenesis/mcp/tool_registry.h:81`). `chart.format_preview` works with own text or with a stored song.

- **Decision**: a second list, "also needed when the call names a stored song", for the two chart tools `score.read`. The server adds it before the
  check (`src/mcp/protocol/server.cpp:359`), so the refusal, the audit and a session's own restriction work as for every right.
- **Rationale**: own text goes on working with `mgl.read`. The first list stays, and with it the class under which the AI roles get these tools
  (`src/mcp/tools/role_tools.cpp:285-293`).
- **Alternatives considered**: `score.read` for both tools always: takes away checking own text. A check inside the tool: the refusal would look
  different, and the audit would say "allowed".

## 2. One rule for names

- **Decision**: `ai::nameForProvider` and `ai::songForProvider` (`include/midigenesis/ai/sent_names.h`) as in the tools that already do it. The open
  places of the spec, point 3, use them; no second rule.
- The lists of changed tracks and sections are made from the stored names. They get the names of the cleaned copy (`Target::shown`, `shownTrack`), so
  an assistant sees one name everywhere.
- `song.info` and `song.history` share their answers with the command line (`workspace.info`, `branch.list`, `history.list`). They are cleaned in the
  MCP tool, not in the shared command (FR-011).
- Root folders: `openSession` gives the folder's own name (`src/mcp/tools/workspace_tools.cpp:97-98`). It becomes the fixed text "Projects folder". No
  tool takes this name; projects are addressed by their id, and `root_id` stays. Names in `workspace.list_projects` are relative to the root, so the
  root's name isn't in them. **Alternatives considered**: leaving the field out: the answer's form asks for it, and hosts may read it.

## 3. Addressing

`findBranch` takes a name or an id (`src/workspace/service.cpp:52`), and the branch's id is in the answer of `song.info`. Tracks have `id:<n>`. A name
of a section goes to the tool as shown; the tools that take one compare with the stored name today. They get the way back that `SentTrackNames` has
for tracks: first the stored name, then the shown one; if two fit, it is refused.

## 4. Chart text

`orch::plainChartText` drops comments (`src/orchestration/song_tools.cpp:849`). An assistant that patches a block sends the whole block; comments that
it never saw would be gone after **Apply**.

- **Decision**: the same function gets a second way that keeps comment lines and cleans them. The roles keep the first way (FR-010).
- The number of lines stays, so line numbers in findings and changes still fit.
- `source_sha256` stays the one of the stored text. A new field `replaced_lines` lists the lines in which something was replaced; it is missing when
  there are none, so unchanged answers keep their bytes.

## 5. No placeholder in the song

`chart.patch` compares `old_block_sha256` with the stored block (`src/orchestration/chart_patch.cpp:199`). An assistant can only have the sum of the
text it saw. If something was replaced there, the sums differ, and the patch is refused before anything is kept. T010 proves it. The refusal text says
that the block holds text that was replaced for the assistant, and that the person can change it in the studio.

## 6. How to be sure about "every tool"

`tests/core_standalone/mcp_sent_names_check.cpp` already goes through a list of tools with a song from a stranger's file. The new test takes the list
of tools from the servers themselves and needs an entry (arguments, or a reason for an exception) for each. A new tool without an entry turns it red.

## 7. Pinned texts

`tests/fixtures/mcp/interop/tools.catalog.txt` and the generated tool catalog hold rights and descriptions; both change on purpose.
`tests/fixtures/mcp/role-tool-texts.tsv` holds what the roles are told; it stays (FR-010), so the sentence that role_tools.cpp:251-253 removes from
the description has to be adapted in both places.
