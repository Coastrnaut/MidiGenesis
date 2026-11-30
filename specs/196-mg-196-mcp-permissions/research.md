# Research: MG-196 MCP permissions

## R1 Where consent lives in MCP

- Decision: enforce grants inside the server, set by the user in the server's launch configuration (or by the embedding studio).
- Rationale: the MCP tools page (docs/mcp/protocol.md P6, accessed 2026-11-30) describes tools as model-controlled with a human in
  the loop at the host; hosts may or may not prompt, so the server cannot rely on host prompts. MCP security best practices
  (register S076) call for least privilege and explicit consent; launch configuration is edited by the user, not the model.
- Alternatives: elicitation per call (rejected: requires server-to-client requests, which MG-184 excludes); trusting host prompts
  only (rejected: host-dependent).

## R2 Denial shape

- Decision: a tool result with `isError: true` and a typed message, not a JSON-RPC error. Unknown tools stay `-32602`.
- Rationale: the tools page treats execution failures as results the model can read and act on (here: tell the user how to
  grant); the six-code error policy (docs/mcp/protocol.md) is unchanged.

## R3 Listing

- Decision: `tools/list` keeps listing every tool regardless of grants.
- Rationale: 2026-07-28 says the list must not vary per connection or as a side effect of other requests (P6); a stable list also
  keeps goldens stable. The `_meta` capabilities tell the client which grant a tool needs.

## R4 Audit content

- Decision: tool name, class, capabilities, decision, outcome, duration; never arguments or results (they may hold user music or
  text); capacity 256, oldest dropped; total counter.
- Rationale: accountability without data retention; matches the provider audit approach of MG-180 (no payloads).

## R5 Forbidden words

- Decision: extend the segment list with credential/secret/password/token/apikey/keychain/keyring/vault and
  network/web/fetch/upload/curl/wget/browser; verified against every built-in name, capability and input property (no collisions;
  `key`, the musical key argument, is deliberately not listed).
