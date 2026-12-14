# MCP server: setup and reference

What this is: the setup and reference page for the two local MCP servers that let an assistant program call
MidiGenesis tools.
How to run it: build the Release preset, then add the server to your MCP host as shown in the setup section below.

MidiGenesis ships two local MCP servers. An MCP host such as Claude Code or Claude Desktop starts them and calls their
musical tools; MidiGenesis itself contacts no model through them.

| Server | What the host can do |
|---|---|
| `midigenesis_mcp` | Read, analyse, generate and (with grants) build candidates in workspace projects under the roots you name |
| `midigenesis_ws_mcp` | Read one song workspace and, with `--grant-propose`, propose changes to it |

`midigenesis_mcp` is a local stdio server (newline-delimited JSON-RPC on stdin and stdout, logs on stderr). It opens no
socket, has no shell, file-system or network tools, and reads only the workspace roots named with `--root`.

```console mg-verify
$ midigenesis_mcp --version
midigenesis_mcp ...
$ midigenesis_mcp --help
usage: midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--grant candidate.write] [--grant export.render]
...
```

The server currently registers <!--count:mcp-tools-->84 tools (counted from its own `tools/list` answer by the
documentation checker). Every tool, with its capabilities and side-effect class, is in the [tool catalog](../../tests/resources/generated/mcp/tool-catalog.md).

## Set up

### 1. Install a copy outside the build tree

Do not register `build\...\midigenesis_mcp.exe`. A host keeps the server running, and Windows locks a running
executable, so the next rebuild fails to replace it. Install a copy:

```powershell
$dest = "$env:LOCALAPPDATA\MidiGenesis\mcp"
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item build\windows-msvc\Release\midigenesis_mcp.exe $dest
& "$dest\midigenesis_mcp.exe" --version
```

The executable links only the Qt-free core, so it needs no other file. Repeat the copy (with the host stopped or the
server disconnected) to update.

### 2. Print the configuration

The server prints the host configuration for you. It never edits a host configuration file; you paste or merge the
output yourself.

```powershell
& "$env:LOCALAPPDATA\MidiGenesis\mcp\midigenesis_mcp.exe" --print-config all `
    --root "$env:USERPROFILE\Music\MidiGenesis" --grant candidate.write
```

- `--print-config claude-code|mcp-json|claude-desktop|all`; `--name NAME` (default `midigenesis`); `--exe PATH`
  (default: the running executable); `--scope local|project|user` (Claude Code, default `local`); `--root DIR`
  (repeatable, absolute); `--grant candidate.write|export.render` (repeatable).
- Printed paths are always absolute. Relative paths, network paths, paths with `"` or control characters, other
  grants, bad names and unknown hosts are refused with exit 2 and nothing on stdout.
- The output also lists the tools that run under the default grants, in the names the host uses.

### 3a. Claude Code

Run the printed `claude mcp add --transport stdio --scope local midigenesis -- ...` command, then check that
`claude mcp list` shows the server as connected. For a shared project, use `--scope project` or paste the printed
`.mcp.json` document into `.mcp.json` at the project root (Claude Code asks for approval before first use in
interactive sessions).

Claude Code shows each tool as `mcp__<server>__<tool>` with every dot replaced by an underscore:
`workspace.open_session` becomes `mcp__midigenesis__workspace_open_session`. Use the underscored names in
`--allowedTools` and in `permissions.allow`; `mcp__midigenesis` allows every tool of the server.

```text
claude -p "Open a MidiGenesis session, list the projects and summarize the first one" --allowedTools "mcp__midigenesis__workspace_open_session,mcp__midigenesis__workspace_list_projects,mcp__midigenesis__workspace_open_project,mcp__midigenesis__score_summary,mcp__midigenesis__workspace_close_session"
```

### 3b. Claude Desktop

Settings > Developer > Edit Config opens `%APPDATA%\Claude\claude_desktop_config.json`. Merge the printed
`claude_desktop_config.json` entry into its `mcpServers` object (keep your other servers), save, fully quit Desktop
(also from the notification area) and start it again. The server's stderr goes to
`%APPDATA%\Claude\logs\mcp-server-midigenesis.log`; connection errors to `%APPDATA%\Claude\logs\mcp.log`. These
Desktop steps follow the official MCP documentation; they have not been observed in this project.

## Grants and permissions

Default grants are read only: reading, previews, inspection and opening or closing sessions work; nothing is written.
You add grants when you register the server:

- `--grant candidate.write` lets tools build temporary in-memory candidates (candidate writes, edits and their undo,
  `*.apply` tools, `evolve.search`).
- `--grant export.render` lets export tools return MIDI, MusicXML or audio previews as content.

Nothing is ever written to disk by tools, no tool accepts a path, and `project.mutate` can never be granted from the
command line (any other grant value exits 2). A call whose capabilities are not granted is refused with
`mcp.permission.denied` and nothing runs. The read-only tool `permissions.status` shows what is granted and the latest
calls in the server's audit, which records tool, decision and outcome but never arguments or results.

## Running and limits

```text
midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--grant candidate.write] [--grant export.render]
```

The transport is stdio only: stdout carries only JSON-RPC responses, stderr carries log lines (`--verbose` adds one
debug line per message), and the server exits 0 when stdin ends and 2 on an unknown argument. Tool calls have a 10 s
budget; messages over 1 MiB are refused. Each tool error text starts with a stable dotted code. Calls are rate limited
per server and per session, results over 256 KiB are refused (not truncated), and a session holds at most 16 open
projects and 32 candidates; `workspace.quota` reports the current limits and usage. The full list of bounds is in the
[protocol notes](../lab/reference/mcp/protocol.md).

No tool stores a candidate that changes locked material: a locked track, note, chord or section, or a region lock. The
refusal says `locks.refused` (or the narrower code of the step that found it) with the track, the bars and the lock, and
`edit.preview` says the same before. `evolve.search` turns such versions down and goes on with others.

## Workspace server

`midigenesis_ws_mcp --workspace DIR [--grant-propose]` is bound to one song workspace. It offers `song.info`,
`song.read`, `song.history` and `song.export`; with `--grant-propose` also `song.propose` and `song.compose_draft`
(the offline full-song workflow, stored as draft candidates). Without the grant it opens the workspace read-only and
takes no lock. No tool approves proposals or changes locks: you approve proposals in the studio. Only when you start
it with `--grant-merge BRANCH` does it offer `song.merge` and `song.promote`, which merge only into the branch you
named. See also the [workspace command line](../cli/README.md#midigenesis_ws-commands).

## Supported revisions

Supported revisions: `2026-07-28`, `2025-11-25`

`2026-07-28` is the modern revision (no handshake; every request carries its version). `2025-11-25` is the newest
legacy revision, opened with an `initialize` request. Older legacy revisions are not served; a legacy `initialize`
naming them is answered with `2025-11-25` and the client decides whether to continue.

## Troubleshooting

| Symptom | Cause and fix |
|---|---|
| `claude mcp list` shows "Failed to connect" | run the printed command line yourself with `--version`; check absolute paths; see `claude mcp get midigenesis` |
| Allowed tools are still denied | use underscored names (`mcp__midigenesis__score_summary`), not dotted ones |
| Rebuild fails with "cannot open file ... midigenesis_mcp.exe" | a host runs the build-tree executable; register an installed copy |
| Desktop does not show the server | JSON syntax, absolute paths, full restart; read `mcp.log` |
| `tools/call` result refused as too large | tools page their output and refuse results over 256 KiB; ask for a smaller page |

More detail: [registering the server](../lab/reference/mcp/host-configuration.md) and the full
[protocol notes](../lab/reference/mcp/protocol.md).
