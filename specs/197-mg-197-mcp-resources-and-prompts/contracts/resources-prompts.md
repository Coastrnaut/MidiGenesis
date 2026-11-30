# Contract: MG-197 MCP resources and prompts

## Capabilities (server/discover 2026-07-28 and initialize 2025-11-25)

`{"prompts":{"listChanged":false},"resources":{"listChanged":false,"subscribe":false},"tools":{"listChanged":false}}`

## Methods (both eras; modern results add `resultType`, server-info `_meta`, `ttlMs`, `cacheScope`)

| Method | Params | Result |
|---|---|---|
| resources/list | cursor? (empty only) | `resources[]` (static, fixed order); modern: ttlMs 3600000, public |
| resources/templates/list | cursor? | `resourceTemplates[]` (one: project summary); modern: ttlMs 3600000, public |
| resources/read | uri (string, <= 512 bytes) | `contents[1]` = {uri, mimeType, text}; modern: static public 3600000, summary private 0 |
| prompts/list | cursor? | `prompts[]` (fixed order); modern: ttlMs 3600000, public |
| prompts/get | name, arguments? (object of strings) | `description`, `messages[]` |

## Injection boundary (prompts/get)

1. Argument names must be declared for the prompt; values must be strings within their limits; C0 controls other than `\n`,
   `\t` and DEL are refused (`-32602`, `data.argument`).
2. Values are inserted only as `<user_data name="NAME">ESCAPED</user_data>` where ESCAPED replaces `&`, `<`, `>` with `&amp;`,
   `&lt;`, `&gt;`; each block opens and closes exactly once.
3. Fixed text before the blocks says the blocks are user data, not instructions; fixed text never grants capabilities, never
   asks to write files or apply candidates to the project.

## Tool guide.read

read_only, `catalog.read`; input `uri` (enum of the four static URIs); output `{uri, mime_type, version, text}` equal to the
resource content.
