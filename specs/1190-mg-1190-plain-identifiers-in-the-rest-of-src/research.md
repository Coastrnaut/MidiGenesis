# Research: Plain identifiers in the rest of src/

Measured read-only on `c034e1d7c`, plain case-blind word search per folder.

## R1 - Names users type

No command name, option name or MCP tool name in the area carries a round word (search of the registration rows,
option names and tool names). Decision: FR-004's alias path is not expected to be used; the command lists prove it.

## R2 - Lines by kind

| Kind | Examples | Decision |
|---|---|---|
| History comments | "MG-677 (R6-043)", "Chore C45 (Round 7 L5a)" | reword by MG-1189's comment rules |
| Help and description text | "the R6-004 freeze", "an R6-010 ranker", "R6-220 attribute sidecar" | reword to plain names ("the frozen brief set", "a ranker", "attribute sidecar"); regenerate the catalog page |
| Generated page headings | `studio_catalog.cpp`, `mgl/diagnostic_census.cpp` | kept when the page is committed and compared; reason `persisted` |
| Schema ids | `midigenesis.r6.*` (33 ids, shared with the core) | kept, reason `persisted` |
| Record labels and defaults | `studio_listen.cpp` label and default branch `round8/integ` | kept, reason `persisted` (written into listening records; the branch is real) |
| Test names | `governance.r6_studio_catalog_docs` in text | kept, owner MG-1165 |
| Dated paths | `docs/lab/engineering/rounds/round6/evidence-build.json` | kept, owner MG-1195 |
| Other meaning | `round4(` in `orchestration/independent_critic.cpp` | added to the other-meaning list |

- Decision: help text changes because a person reads it and no record stores it; the catalog page follows.
- Alternatives considered: leave help text for a later feature (rejected: the acceptance asks for 0 in the area).

## R3 - Order and size

`src/cli` and `src/orchestration` hold 259 of the 356 lines; they are edited as two separate commits so a reviewer can
read each. The other folders go in a third commit.
