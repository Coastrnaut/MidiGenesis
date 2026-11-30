# Contract: MG-196 MCP permissions

## Enforcement (McpServer tools/call)

1. Unknown tool -> JSON-RPC `-32602` (unchanged); audited as `unknown_tool`, outcome `not_run`.
2. Effective grants = server policy, intersected with the session restriction when `arguments.session_id` names a restricted
   session.
3. Missing capabilities -> result `{content:[{type:text,text:"mcp.permission.denied: ..."}], isError:true}`; no argument
   validation, no handler; audited `denied` / `not_run`; stderr info line `denied <tool> (missing <caps>)`.
4. Otherwise the registry call runs as before; audited `allowed` with outcome `ok` or `error` and duration.
5. `ToolContext::exportAllowed` = `export.render` effective grant (MG-195 handler check stays).

## Command line

`midigenesis_mcp [--grant candidate.write] [--grant export.render]`; any other `--grant` value -> stderr message, exit 2, nothing
on stdout.

## Tool `permissions.status`

Class read_only; capability `audit.read`. Input: `session_id`? (opaque), `audit_limit` 0..100 (20). Output per data-model.md. Needs
the server context (`ToolContext::permissions`, `::audit`); without it returns `mcp.permission.unavailable`.

## Registry

Closed set: audit.read, candidate.write, catalog.read, export.render, mgl.read, project.mutate, score.read, workspace.session.
Forbidden segments (names, capabilities): shell exec process spawn cmd file path fs dir net http url socket download credential
credentials secret secrets password passwd token tokens apikey keychain keyring vault network web fetch upload curl wget browser.
