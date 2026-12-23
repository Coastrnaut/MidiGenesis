# Research: MG-4067

## R1 Fault confirmed (2026-12-22, slot 7)
src/qt/claude_cli_provider.cpp:85 parses the stream, then :89-90 replace it with `failedResponse(r.failure)` whenever the
invoker set a failure (idle limit, wall limit, cancel), even when the stream holds a complete result.
src/qt/cli_studio_route.cpp:549-560 writes the reply file only for a non-empty text; no transcript folder is set
(cli_studio_route.cpp:437-442), so the reply is on no disk.

## R2 What counts as complete
Decision: `stream.sawResult && stream.response.ok` (the parser's own verdict: a success result line, not an error result,
no void rule). Alternatives: any text present (rejected: a cut-off stream may carry text from an assistant line).

## R3 Cancel after the result
Decision: report the cancel (the person asked to stop; the reply is not used) and save the reply. Alternative: return it
as ok (rejected: a cancel must not apply anything).

## R4 Where the stream goes
Decision: `replies/call-N.stream.jsonl` beside the reply files in the provider folder, named `stream_path` in the call
record; the provider folder is local (not in the portable archive). Alternative: the invoker's transcript folder (rejected:
it writes for every call and changes the invoker for the factory too).
