# Research: MG-1281

## R1 Where to derive the categories
- Decision: a receive recorder (a ModelProvider decorator) around the provider inside dispatchProvider records the
  request at `send`; categories come from that recorded request.
- Rationale: AC-2 asks for categories from what the mock receives; the decorator sees exactly the object passed on.
- Alternative: derive from the caller's request before dispatch (same bytes today, but not "received").

## R2 Category set
- Decision: system, user_text, assistant_text, tool_calls, tool_results, tool_definitions, output_schema; empty texts skipped.
- Rationale: covers every field of StructuredRequest that carries content to the provider.

## R3 E15 counter keys
- Decision: E15 analysis unchanged (see spec FR-006 and Clarifications): the MG-948 recordings lack network_objects.

## R4 Transport counters
- Decision: 0 with `transport_source` "studio CLI has no network code; mock and replay providers run in-process".
- Rationale: the studio CLI refuses claude/cloud/local before any dispatch (resolveProvider); stated, not measured.
