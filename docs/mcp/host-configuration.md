# Registering the MidiGenesis MCP server with Claude Code and Claude Desktop

Feature MG-198. Generator: `midigenesis_mcp --print-config` (`include/midigenesis/mcp/host_config.h`). Tests:
`test_mcp_host_config`, `mcp.print_config`, `mcp.print_config_refused`, `core.mcp_standalone` (MG-198 step). Protocol pin and
compatibility matrix: [protocol.md](../lab/reference/mcp/protocol.md). End-to-end session and recipes: [end-to-end.md](../lab/reference/mcp/end-to-end.md) (MG-201).

The generator only **prints** configuration. It never edits a host configuration file; you paste or merge the output yourself.

## Evidence: observed vs documented

| Host | Status | Evidence |
|---|---|---|
| Claude Code 2.1.312 (headless, Windows) | **observed handshake and tool calls**, 2026-11-30, by the owner: local scope, server started from `%LOCALAPPDATA%\MidiGenesis\mcp\midigenesis_mcp.exe --root %LOCALAPPDATA%\MidiGenesis\mcp-workspace`; six read-only tools called (open session, list projects, open project, score summary, metrics catalog, close session) | `.autonomy/evidence/MG-201/real-client-session/claude-code-session.json` |
| Claude Desktop (Windows) | **documented only**: no handshake observed in this project; everything below about Desktop comes from the official page (H2) | none |

## Official sources (read on the development machine, accessed 2026-11-30)

| Ref | Page | Facts used |
|---|---|---|
| H1 | https://code.claude.com/docs/en/mcp | `claude mcp add [options] <name> -- <command> [args...]` (everything after `--` goes to the server untouched); `--transport stdio`; `--scope local` (default; this project only; stored in `~/.claude.json` under the project path), `project` (`.mcp.json` in the project root, shared; interactive sessions ask for approval first; `claude mcp reset-project-choices`), `user` (all projects, `~/.claude.json`); a `.mcp.json` entry without `type` is a stdio server; `${VAR}` / `${VAR:-default}` expansion in `command`, `args`, `env`; `claude mcp list` (health), `claude mcp get NAME`, `claude mcp remove NAME`; `MCP_TIMEOUT` (startup), `MCP_TOOL_TIMEOUT` and per-server `timeout`; on Windows Claude Code closes stdin, then ends the process tree 300 ms later; tool full names `mcp__<server>__<tool>` (tools whose full name exceeds 128 characters are left out); `mcp__<server>` in a permission rule covers all its tools; output warning above 10,000 tokens, `MAX_MCP_OUTPUT_TOKENS`, successful text results over 50,000 characters saved to a file; stdio servers that take over 3 s to start should be run as an installed program. |
| H2 | https://modelcontextprotocol.io/docs/develop/connect-local-servers | Claude Desktop: Settings > Developer > Edit Config creates or opens `%APPDATA%\Claude\claude_desktop_config.json` (Windows); `mcpServers` -> name -> `command`, `args`, optional `env`; Windows paths with doubled backslashes; paths must be absolute; fully quit and restart Desktop after saving; logs in `%APPDATA%\Claude\logs`: `mcp.log` (connections) and `mcp-server-SERVERNAME.log` (the server's stderr). |

## Tool names in the host (observed)

Claude Code shows the server's tools to the model as `mcp__<server>__<tool>` with **every dot replaced by an underscore**:
`workspace.open_session` becomes `mcp__midigenesis__workspace_open_session`. The official page states this replacement for
plugin servers; for a directly registered server it was observed on 2026-11-30 (an allow-list with dotted names was denied by the
client; the underscored names worked). Use the underscored names in `--allowedTools`, in `permissions.allow` of Claude Code
settings, and in instructions you give the model. `mcp__midigenesis` allows every tool of the server. `--print-config` prints the
list of tools that run under the default grants in this form (generated from the registry, never hand-written).

## 1. Install a copy outside the build tree

Do not register `build\...\midigenesis_mcp.exe`. A host keeps the server running, and Windows locks a running executable, so the
next rebuild fails to replace it. Install a copy (PowerShell; the default location used by the owner):

```powershell
$dest = "$env:LOCALAPPDATA\MidiGenesis\mcp"
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item build\windows-msvc\Release\midigenesis_mcp.exe $dest
& "$dest\midigenesis_mcp.exe" --version
```

The executable links only the Qt-free core, so it needs no other file. Repeat the copy (with the host stopped or the server
disconnected) to update. `--print-config` warns on stderr when the executable it is asked to register lies in a build tree.

## 2. Print the configuration

```powershell
& "$env:LOCALAPPDATA\MidiGenesis\mcp\midigenesis_mcp.exe" --print-config all `
    --root "$env:USERPROFILE\Music\MidiGenesis" --grant candidate.write
```

- `--print-config claude-code|mcp-json|claude-desktop|all`; `--name NAME` (default `midigenesis`; letters, digits, `_`, `-`);
  `--exe PATH` (default: the running executable); `--scope local|project|user` (Claude Code, default `local`);
  `--root DIR` (repeatable, absolute); `--grant candidate.write|export.render` (repeatable).
- PowerShell expands `$env:...` before the server sees it, so the printed paths are absolute. Claude Desktop does not expand
  `%VAR%` in `args`; Claude Code expands `${VAR}` in `.mcp.json`, but the generator always prints absolute paths.
- Refusals (exit 2, nothing on stdout): relative paths (`mcp.hostconfig.relative_path`), network paths
  (`mcp.hostconfig.unc_path`), paths with `"` or control characters (`mcp.hostconfig.bad_path`), other grants
  (`--grant` usage error), bad names (`mcp.hostconfig.bad_name`), unknown hosts (`mcp.hostconfig.bad_host`).

## 3a. Claude Code

Run the printed command, for example:

```text
claude mcp add --transport stdio --scope local midigenesis -- C:\Users\you\AppData\Local\MidiGenesis\mcp\midigenesis_mcp.exe --root "C:\Users\you\Music\Midi Genesis" --grant candidate.write
```

Quoting: an argument is wrapped in double quotes when it holds a space, tab or one of `& | < > ^ ( ) ; , %`; backslashes just
before the closing quote are doubled (Windows command-line rules); the same text works in PowerShell and in a command prompt.
Then `claude mcp list` should show the server as connected. For a shared project, use `--scope project` or paste the printed
`.mcp.json` document into `.mcp.json` at the project root (Claude Code asks for approval before first use in interactive sessions).

Headless use with a read-only allow-list (names from the printed list):

```text
claude -p "Open a MidiGenesis session, list the projects and summarize the first one" --allowedTools "mcp__midigenesis__workspace_open_session,mcp__midigenesis__workspace_list_projects,mcp__midigenesis__workspace_open_project,mcp__midigenesis__score_summary,mcp__midigenesis__workspace_close_session"
```

## 3b. Claude Desktop (documented only)

Settings > Developer > Edit Config opens `%APPDATA%\Claude\claude_desktop_config.json`. Merge the printed
`claude_desktop_config.json` document's entry into its `mcpServers` object (keep your other servers), save, fully quit Desktop
(also from the notification area) and start it again. The server's stderr goes to
`%APPDATA%\Claude\logs\mcp-server-midigenesis.log`; connection errors to `%APPDATA%\Claude\logs\mcp.log`.

```json
{
  "mcpServers": {
    "midigenesis": {
      "args": ["--root", "C:\\Users\\you\\Music\\Midi Genesis", "--grant", "candidate.write"],
      "command": "C:\\Users\\you\\AppData\\Local\\MidiGenesis\\mcp\\midigenesis_mcp.exe"
    }
  }
}
```

## Grants and safety

Default grants are read only (MG-196). `--grant candidate.write` lets tools build in-memory candidates; `--grant export.render`
lets export tools return MIDI/MusicXML/audio previews as content. Nothing is ever written to disk by tools, no tool accepts a
path, and `project.mutate` can never be granted from the command line.

## Troubleshooting

| Symptom | Cause and fix |
|---|---|
| `claude mcp list` shows "Failed to connect" | run the printed command line yourself with `--version`; check absolute paths; see `claude mcp get midigenesis` |
| Health check hangs (servers before 2026-11-30) | the server answered only at end of input; fixed (CTest `mcp.stdio_interactive`); reinstall the copy |
| Allowed tools are still denied | use underscored names (`mcp__midigenesis__score_summary`), not dotted ones |
| Rebuild fails with "cannot open file ... midigenesis_mcp.exe" | a host runs the build-tree executable; register an installed copy |
| Desktop does not show the server | JSON syntax, absolute paths, full restart; read `mcp.log` |
| `tools/call` result refused as too large | tools page their output and refuse results over 256 KiB; ask for a smaller page |
