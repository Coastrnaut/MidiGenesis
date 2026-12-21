# Research: full-song record separates generator output from explicit tool selections

No outside source was needed; the points come from the code of MG-1144 and of the MCP music tools.

## R1 Where to see the calls

- **Decision**: wrap the tool handlers in the window loop of the core.
- **Rationale**: both ways of running a tool loop (API and command line) call these handlers, so one place sees all calls.
- **Alternatives considered**: the tool log of the harness. Rejected: it keeps results in shortened form and belongs to the harness.

## R2 What a generator run is

- **Decision**: a result with a list of notes and a `provenance` object.
- **Rationale**: every MidiGenesis tool that composes notes returns both; tools that read a song return notes without it.
- **Alternatives considered**: a list of tool names. Rejected: a new tool would silently be missed.

## R3 First appearance decides

- **Decision**: the input of a call is read before its result, calls in order; the first appearance fixes the group.
- **Rationale**: a note the model gave to a tool is not the tool's, and a generator note the model checks later is still the
  generator's.
- **Alternatives considered**: generator always wins. Rejected: a generator that returns given notes would take them over.

## R4 Calls that were not seen

- **Decision**: compare the number of executed calls the loop reports with the number seen.
- **Rationale**: a restored loop runs no tool; its notes would look like the model's own.
