# Research: MG-197 MCP resources and prompts

## Official sources (accessed 2026-11-30, development machine only)

| Ref | Page | Facts relied on |
|---|---|---|
| R1 | https://modelcontextprotocol.io/specification/2026-07-28/server/resources | `resources` capability with optional `listChanged` and `subscribe` (subscriptions now via `subscriptions/listen`); `resources/list` (cursor, `resources`, `nextCursor`), `resources/read` (`uri` -> `contents[]` of `{uri, mimeType, text}` or `{uri, mimeType, blob}`), `resources/templates/list` (`resourceTemplates[]` with `uriTemplate`, RFC 6570); Resource fields `uri`, `name`, `title`, `description`, `icons`, `mimeType`, `annotations`, `size`; list MUST NOT vary per connection; unknown resource MUST be `-32602` (clients SHOULD also accept legacy `-32002`); MUST NOT return empty `contents` for a missing resource; custom URI schemes allowed per RFC 3986; servers MUST validate URIs. Results carry `resultType: "complete"`. |
| R2 | https://modelcontextprotocol.io/specification/2026-07-28/server/prompts | `prompts` capability with optional `listChanged`; `prompts/list` (cursor), `prompts/get` (`name`, `arguments` map) -> `description`, `messages[]` of `{role: user|assistant, content}`; content types text, image, audio, `resource_link`, embedded `resource`; Prompt fields `name`, `title`, `description`, `icons`, `arguments[]` (`name`, `description`, `required`); invalid name and missing required arguments -> `-32602`; implementations MUST validate prompt inputs and outputs to prevent injection. |
| R3 | https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching | Servers MUST include `ttlMs` (>= 0) and `cacheScope` (`public` or `private`) on complete results of `server/discover`, `tools/list`, `prompts/list`, `resources/list`, `resources/templates/list`, `resources/read`. |
| R4 | https://modelcontextprotocol.io/specification/2025-11-25/server/resources | Same method names and shapes without `resultType`/caching; `subscribe` and `listChanged` optional; `resources/subscribe` for updates; error table suggests `-32002` for "Resource not found" (SHOULD), `-32603` internal. |
| R5 | https://modelcontextprotocol.io/specification/2025-11-25/server/prompts | Same prompt shapes; `-32602` for invalid name and missing arguments; MUST validate inputs and outputs against injection. |

## D1 Error code for unknown resources

- Decision: `-32602` in both eras, with `data.uri` (clipped).
- Rationale: 2026-07-28 requires it and tells clients to accept `-32002` from older servers; the server's six-code policy (MG-182)
  never emits `-32002` (2026-07-28 base protocol forbids it). For 2025-11-25 this deviates from a SHOULD; documented in
  docs/mcp/protocol.md.
- Alternative: era-dependent `-32002` (rejected: re-opens a forbidden code and the policy test).

## D2 Caching hints

- Decision: modern results of the new methods carry `ttlMs`/`cacheScope` (static material public, 3600000 ms; project summaries
  private, 0 ms). Existing `server/discover` and `tools/list` results are NOT changed in this feature (they lack the hints today;
  adding them changes existing golden lines beyond the lead's allowance) - recorded as an open item for the lead.

## D3 URI scheme and identifiers

- Decision: `midigenesis://` custom scheme, versioned path segment (`/v1`), project summaries by opaque session and project ids
  (`s_`/`p_` + 32 hex) only. Any other scheme, any `..`, `%`, backslash or extra segment is "not found".

## D4 Prompt injection boundaries

- Decision: arguments are data, delimited by `<user_data name="...">` blocks with `<`, `>`, `&` escaped, control characters
  refused, lengths bounded; fixed instructions precede and follow the block; prompts never grant capabilities or ask to apply
  changes. Rationale: R2/R5 MUST validate inputs and outputs; escaping makes the block boundary unforgeable.
- Alternative: free interpolation (rejected), refusing any markup character (rejected: musical text may contain `<` rarely).

## D5 Tools-only hosts

- Decision: tool `guide.read` (read only, `catalog.read`) returns the static resources' text by URI enum. Rationale: some hosts
  expose only tools to the model; content parity is tested.
