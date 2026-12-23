# Does an MCP tool say "done" when something is missing? (group R52, 2026-12-23)

Status: PAUSED at 00:49 EST, before any trial. No good or broken input has been sent to a tool. There are no results.
The list of trials is not written yet; it must be added and committed before the first broken input. Exploratory.

## Question

Which MCP tools that change, make, import, propose or export music return a result that is not an error, although a part was not
made, was replaced or was left out, and no field or text names it? An AI sees only the reply.

## Program

- A copy of `MidiGenesis-tmp/check-1996e5c352/bin` in `research-r/runs-52/bin`; the four programs match the source by sha256.
  First 16 characters: `midigenesis_mcp.exe` e1adb67e87630d57, `midigenesis_ws_mcp.exe` 98a729e87bf8082a,
  `midigenesis.exe` f0e8f64ac7bd71d8, `midigenesis_ws.exe` 8a4e9bad073e98ba.
- `midigenesis_mcp` lists 102 tools with both grants (`candidate.write`, `export.render`). This list is all that was asked of it.
  `docs/mcp/README.md` says 83 on this branch; origin/main was not compared.
- `midigenesis_ws_mcp` (`song.*` tools) was only asked for its help text.
- Scripts: `srv52.py` b8f88e01cc642bc0 (JSON-RPC over stdin/stdout), `tools.py` 74112e2f098e6225 (writes `tools.json`, `tools.txt`).
- Own workspace root, own consent file, no provider, no network, one server at a time.

## Rule

The rule and classes of `false-success.md` (group R51), unchanged. FALSE SUCCESS here = the result is not marked as an error, something
is missing, and no field or text names it. The song is read back through the server's read tools and by an export, never judged by the reply.

## Planned, still to be made exact

- 50 to 70 trials, at most two broken inputs per tool: a name or number that is not there, a part no engine can write, one bad item
  among good ones, bars past the end, a proposal that changes nothing.
- Control: one good input per tool must come out WHOLE; a part with `REGISTER C#2..C#2` (R51 fault 2) must be noticed by the reader.
- Everything runs twice and is compared. Faults of R51 are not reported again; only the tools that share them are named.
