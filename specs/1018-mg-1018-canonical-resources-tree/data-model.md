# Data model: MG-1018

## Manifest (`resources/MANIFEST.json`)

| Field | Type | Rule |
|---|---|---|
| `schema` | string | exactly `mg.resources.manifest/1` |
| `resources` | array | one object per resource, order = embed order for icons |

Resource row:

| Field | Type | Rule |
|---|---|---|
| `id` | string | `[a-z0-9][a-z0-9-]*(\.[a-z0-9][a-z0-9-]*)*`, unique |
| `path` | string | relative to `resources/`'s parent (repo root), starts with `resources/`, forward slashes, no `..`, no drive or leading `/` |
| `schema_version` | integer | 1 |
| `sha256` | string | 64 lower-case hex, over bytes with CRLF folded to LF |
| `consumer` | string | target name, e.g. `mg_core` |
| `mode` | string | `embed` or `install` |
| `kind` | string | `design.tokens`, `design.icon`, `ux.ia-catalogue` (selects the generated symbol) |

Validation errors (`resources: row <n> (<id>): <reason>`): `missing file <path>`, `sha256 <want> != <got> for <path>`,
`unknown schema_version <v>`, `duplicate id`, `bad id`, `absolute path`, `path escapes the tree`, `unknown mode`,
`unknown kind`; manifest-level: `schema is not mg.resources.manifest/1`, `unlisted file <path>` (an `.svg` in an
embedded icon folder without a row).

## Generated sources (unchanged symbols)

- `mg::roll::detail::kDesignTokens[]`, `kDesignTokensSize`
- `mg::shell::detail::kEmbeddedIcons[]` ({file, data, size}), `kEmbeddedIconCount` (sorted by file name)
- `mg::shell::detail::kIaCatalogue[]`, `kIaCatalogueSize`

## Prompt lookup

`requirePrompt(id, version=0)` → entry, or error `orch.prompt.unknown` with message `unknown prompt <id> v<version>`
(`newest` when version 0).
