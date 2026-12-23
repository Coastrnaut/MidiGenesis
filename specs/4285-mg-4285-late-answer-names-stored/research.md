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

## R5: not repaired here

- A result over 256 KiB is refused with `mcp.inspect.too_large`, and a result that does not fit its description with `mcp.tool.bad_output`. Both
  happen after storing, so they can hide stored candidates in the same way.
- `docs/mcp/README.md:956` says "10 s per tool call, then `mcp.tool.timeout`". After this feature it needs "a tool that stores sends its own
  answer". Another branch changes the documents, so the lead gets the sentence.
