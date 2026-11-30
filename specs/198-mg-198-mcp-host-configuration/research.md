# Research: MG-198 MCP host configuration

All pages read on the development machine on 2026-11-30 (no product network access).

## R1 - Claude Code (https://code.claude.com/docs/en/mcp, accessed 2026-11-30)

- Decision: print `claude mcp add --transport stdio [--scope S] <name> -- <exe> <args...>` and a `.mcp.json` entry
  `{"mcpServers":{"<name>":{"type":"stdio","command":...,"args":[...]}}}`.
- Facts: syntax `claude mcp add [options] <name> -- <command> [args...]`; everything after `--` is passed to the server untouched;
  scopes `local` (default, current project, stored in `~/.claude.json` under the project path), `project` (`.mcp.json` in the
  project root, approval prompt in interactive sessions, `claude mcp reset-project-choices`), `user` (all projects,
  `~/.claude.json`); an entry with no `type` is read as stdio; `${VAR}` and `${VAR:-default}` expansion in `command`, `args`,
  `env`; `claude mcp list` shows health, `claude mcp get NAME`, `claude mcp remove NAME`; `MCP_TIMEOUT` (startup),
  `MCP_TOOL_TIMEOUT`, per-server `timeout`; on Windows Claude Code closes stdin, then ends the process tree 300 ms later;
  output warning above 10,000 tokens, `MAX_MCP_OUTPUT_TOKENS`, successful text results over 50,000 characters saved to a file
  unless the tool declares `_meta["anthropic/maxResultSizeChars"]`; tool full name `mcp__<server>__<tool>`, tools whose full name
  exceeds 128 characters are left out; plugin form replaces characters outside `A-Z a-z 0-9 _ -` with `_`; permission rule
  `mcp__<server>` covers all tools of a server; slow stdio servers (> 3 s start) should use the installed program.
- Observed (R3): direct (non-plugin) servers also get dots replaced by underscores (`workspace.open_session` ->
  `mcp__midigenesis__workspace_open_session`); allow-lists with dotted names were denied.
- Alternatives: `claude mcp add-json` (equivalent; not printed to keep one command form).

## R2 - Claude Desktop (https://modelcontextprotocol.io/docs/develop/connect-local-servers, accessed 2026-11-30)

- Decision: print a complete `claude_desktop_config.json` document with absolute, backslash-escaped paths and notes.
- Facts: Settings > Developer > Edit Config creates/opens `%APPDATA%\Claude\claude_desktop_config.json` (Windows);
  `mcpServers` -> name -> `command`, `args`, optional `env`; paths must be absolute; fully quit and restart Desktop after edits;
  logs in `%APPDATA%\Claude\logs`: `mcp.log` (connections) and `mcp-server-SERVERNAME.log` (server stderr); a `${APPDATA}`
  ENOENT case is fixed with an explicit `env` value (so Desktop does not expand variables for the server).
- No Desktop handshake was observed in this run: documented only.

## R3 - Observed client session (owner, 2026-11-30)

`.autonomy/evidence/MG-201/real-client-session/claude-code-session.json`: Claude Code 2.1.312 headless, server registered at
local scope from `%LOCALAPPDATA%\MidiGenesis\mcp\midigenesis_mcp.exe` with a `--root`; six read-only tools called; allow-list
needed underscored names; the build-tree executable was avoided because Windows locks a running executable during rebuilds; the
health check initially failed because the server only answered at end of input (fixed before MG-198, CTest
`mcp.stdio_interactive`).

## R4 - Windows argument quoting

- Decision: quote with double quotes when an argument contains whitespace or one of `&|<>^();,%`, double backslashes that
  precede the closing quote, refuse `"` and control characters (Microsoft "Parsing C command-line arguments" rules).
- Alternatives: PowerShell-specific escaping (backtick) - rejected: the quoted form works in both shells for paths.

## R5 - Build-tree detection

- Decision: path heuristic (component `build`, `out`, `build-*`, `cmake-build*`), warning only. Alternative: probe for
  `CMakeCache.txt` - rejected (file access in the toolservice layer).
