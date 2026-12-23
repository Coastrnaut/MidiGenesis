# Contract: diagnostics output of `midigenesis mgl validate|compile|lint`

Text (stderr), with a known position: `<file>: <line>:<col> "<quote>": <severity> <code>: <message>[ (hint: ...)]`.
Without a quote: unchanged (`<file>: <line>:<col>: ...` or `<file>: <path>: ...`).
JSON (`--json`): each diagnostic object may add `"quote": "<text>"`; every other key and its value is unchanged.
New code: `mgl.arr.instrument_role_forbidden` (error, name "instrument not allowed for this role").
New refusal of song-text readers given an MGL plan: `input.mgl_plan`.
Unchanged: MCP `mgl.validate`, `studio plan lint`, AI repair prompts, workspace envelopes.
