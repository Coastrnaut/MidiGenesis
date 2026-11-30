# Contract: tool catalog (MG-200)

- `mg::mcp::Json toolCatalog(const ToolRegistry&)` - pure, deterministic; calls the discovery tools through `ToolRegistry::call`
  with a default context (no workspace).
- `std::string toolCatalogMarkdown(const Json& catalog)` - ASCII Markdown, LF line endings, fixed headings: Counts, Counting rule,
  Variants, Tools (one table row per tool).
- `midigenesis_mcp --print-catalog` - prints the Markdown for the built-in registry and exits 0.
- `docs/mcp/tool-catalog.md` - committed output; CTest `mcp.tool_catalog_current` fails when it differs.
