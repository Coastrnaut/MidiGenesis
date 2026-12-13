# Registering the MidiGenesis MCP server with Claude Code and Claude Desktop

Feature MG-198. Generator: `midigenesis_mcp --print-config` (`include/midigenesis/mcp/host_config.h`). Tests:
`test_mcp_host_config`, `mcp.print_config`, `mcp.print_config_refused`, `core.mcp_standalone` (MG-198 step). Protocol pin and
compatibility matrix: [protocol.md](protocol.md). End-to-end session and recipes: [MCP end-to-end: compose, analyze, revise and export through the server](#mcp-end-to-end-compose-analyze-revise-and-export-through-the-server) (MG-201).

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

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

## API and MCP setup

MidiGenesis composes offline with its own engines. Two optional integrations connect it to language models;
both are off until you turn them on, and neither is needed for anything in the [tutorial](../guides/tutorial.md).

| Integration | Direction | Where it is configured | Reference |
|---|---|---|---|
| Model providers (Claude over the official API, a local OpenAI-compatible server such as LM Studio, approved compatible HTTPS hosts) | MidiGenesis studio calls a model | Studio, **File > Connect AI...**; advanced settings in *AI providers > Setup* (the Models panel, *View > Panels > Models*) | [provider operations](../guides/provider-operations.md), [security](../../engineering/security/security.md) |
| MCP server `midigenesis_mcp` | An MCP host (for example Claude Desktop or Claude Code) calls MidiGenesis tools | The host's MCP configuration | [MCP protocol pin and tools](protocol.md) |
| MCP server `midigenesis_ws_mcp` | An MCP host reads one song workspace and, with `--grant-propose`, proposes changes to it | The host's MCP configuration | [workspace command line](../guides/workspace-cli.md) |

Mocks are used in automated tests only and are never reported as real model results. A recorded real run with a
provider is owner-run validation (MG-181: one owner-approved run with Claude and with a local Qwen model recorded).

### Model providers (studio)

1. **Connect in one step.** **File > Connect AI...** connects Claude with only your API key, or offers a model
   running on this computer; nothing is sent until you agree
   ([connect Claude in one step](../guides/provider-operations.md#connect-claude-in-one-step-mg-587)). The steps below are the
   advanced path.
2. **Network mode.** Networking is off by default. In *AI providers > Setup* (the Models panel) choose *Local only
   (this machine)* (a server on this computer, for example LM Studio) or *Approved remote providers (HTTPS
   allowlist)* (HTTPS hosts on the allowlist, for example the Claude API). Nothing is contacted when you only enter a URL. See [security](../../engineering/security/security.md#defaults).
3. **Claude.** Store an API key in Windows Credential Manager from the same panel, or load a key file you keep
   outside version control ([key files](../guides/provider-operations.md#claude-api-keys-from-a-key-file-mg-169mg-172-amendment)).
   Keys are shown masked and redacted from every log. Each destination and model asks for consent before the first
   request.
4. **Local model.** Any OpenAI-compatible server on this computer works. For LM Studio, start its server and choose
   the LM Studio preset ([local models with LM Studio](../guides/provider-operations.md#local-models-with-lm-studio-mg-178)). A
   local server needs no consent and no key. Tested example: `qwen/qwen3.8-27b` in LM Studio (MG-128, MG-181);
   license Apache-2.0 as stated on its official model card, <https://huggingface.co/Qwen/Qwen3.8-27B>.
5. **Budgets and limits.** Requests are limited by time, tokens, rate and cost; see
   [cost and rate budget](../guides/provider-operations.md#cost-and-rate-budget-mg-176) and
   [resilience](../guides/provider-operations.md#provider-resilience-mg-177). A provider is never used as a silent fallback.
6. **Privacy and audit.** What is sent, retained and logged is described in
   [privacy and retention](../guides/provider-operations.md#privacy-and-retention-mg-179) and
   [session audit and replay](../guides/provider-operations.md#session-audit-and-replay-mg-180).

The command-line tool never contacts a model: `generate --prompt` uses the offline rule-based planner and reports
`engine=algorithmic` ([engines guide](../../../guides/engines.md#prompts)).

### MCP server

`midigenesis_mcp` is a local stdio server (newline-delimited JSON-RPC on stdin and stdout, logs on stderr). It opens no
socket, has no shell, file-system or network tools, and reads only the workspace roots named with `--root`.

```console mg-verify
$ midigenesis_mcp --version
midigenesis_mcp ...
$ midigenesis_mcp --help
usage: midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--grant candidate.write] [--grant export.render]
...
```

The server currently registers <!--count:mcp-tools-->77 tools (counted from its own `tools/list` answer by the
documentation checker). Tools that change a project or write candidates need `--grant candidate.write`; rendering
and export need `--grant export.render`. Every tool, its capabilities and its side-effect class are listed in
[the protocol page](protocol.md#tools-mg-183).

**Registering the server in a host.** Use absolute paths and a dedicated workspace folder; the recipe for Claude
Desktop and Claude Code is in [registering the server](#registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop).
`midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop|all` prints the host configuration for you
(MG-198); tool bounds and quotas, the tool-count target and an end-to-end session are described in
[the protocol page](protocol.md#bounds-quotas-and-fuzzing-mg-199).

### Status

- The role profiles (MG-203..MG-217), agent coordination, critique iteration, context compression and the composer
  session UI (MG-218..MG-221), the provider studio and the composer workbench (MG-292, MG-293) have passed their gates.
- One owner-approved real provider smoke run (MG-181) and the cloud integration regression (MG-298) have passed.

## MCP end-to-end: compose, analyze, revise and export through the server

Feature MG-201. Host setup: [host-configuration.md](#registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop). Protocol and bounds: [protocol.md](protocol.md).

### Two kinds of evidence, kept apart

| Kind | What it proves | Where | How often |
|---|---|---|---|
| Scripted protocol client (no model) | The server side of a full session works: a host process keeps stdin open and drives compose, analyze, revise and export steps in the legacy era (2025-11-25, after `initialize`) and then in the modern era (2026-07-28, per-request metadata) on the same process; the server answers each request in turn, exports are returned as content, the workspace is unchanged, stdout carries only JSON-RPC, and the server exits 0 at end of input | CTest `mcp.end_to_end` (`tests/scripts/mcp_end_to_end.py`); transcript of the gate run: `.autonomy/evidence/MG-201/automated-session/transcript.json` | every build (when Python 3.10+ is available, like `mcp.stdio_interactive`) |
| Real Claude client | A real host connects to the installed server, sees the tools with host-side names, and a model calls them | `.autonomy/evidence/MG-201/real-client-session/claude-code-session.json`: Claude Code 2.1.312, headless, 2026-11-30, run by the owner with his signed-in account; six read-only tools (open session, list projects, open project, score summary, metrics catalog, close session) | once, by the owner; repeat with the recipe below |

The real-client file is never edited by tooling. Its SHA-256 (computed with carriage returns removed) is
`d322560ca85d63383c71ed2d26d5446a1dda406c189e7856e1a340caa528bf13`; `core.mcp_standalone` (MG-201 step) fails if it changes.

Claude Desktop: no session was observed in this project; the Desktop recipe below is **documented only** (official page S125).

### The scripted session (CTest `mcp.end_to_end`)

The test writes an original two-track study (C major, I-vi-IV-V, 8 bars, BASS and LEAD) into a temporary workspace and starts
`midigenesis_mcp --root <temp> --grant candidate.write --grant export.render`.

| Phase | Requests (legacy era) | Checked |
|---|---|---|
| Connect | `initialize` (2025-11-25), `notifications/initialized`, `tools/list`, `resources/read` of the MGL guide | negotiated revision; required tools listed |
| Open | `workspace.open_session`, `workspace.list_projects`, `workspace.open_project` | the study is listed and opened |
| Analyze | `score.summary`, `evaluate.metrics` | tracks BASS and LEAD; at least 100 metrics |
| Compose | `harmony.progression` (idea), `generator.apply` (regenerate LEAD bars 1-4 into candidate 1) | candidate id and revision |
| Analyze the change | `evaluate.compare` (project vs candidate 1) | comparison rows |
| Revise | `edit.apply` on candidate 1 (transpose BASS +2 into candidate 2), `score.summary` of candidate 2 | base revision = candidate 1; project unchanged |
| Export | `export.midi` of candidate 2 | `MThd` header, SHA-256 equals the reported digest, `written_to_disk` false |
| Account | `workspace.quota`, `permissions.status`, `workspace.close_session` | calls counted; grants and audit |

Then, on the same process with `_meta` on every request (modern era): `server/discover`, a second session, `export.musicxml`
(`score-partwise` root) and close. Finally stdin is closed: exit code 0 within 10 s, every stdout line is a JSON-RPC response, the
workspace digest equals the one before the run. 19 tool calls in 23 requests.

Offline: the server contains no socket, HTTP or process-launch code (surface scan, `governance.threat_model`); the test uses only
the local process and a temporary directory; the Qt-free core preset runs `core.mcp_standalone`.

### Manual recipe: Claude Code (observed host)

1. Install a copy of the server and register it (see host-configuration.md), with the grants this session needs:

   ```powershell
   & "$env:LOCALAPPDATA\MidiGenesis\mcp\midigenesis_mcp.exe" --print-config claude-code `
       --root "$env:LOCALAPPDATA\MidiGenesis\mcp-workspace" --grant candidate.write --grant export.render
   ```

   Run the printed `claude mcp add ...` line, then `claude mcp list` (should show the server connected).

2. Ask for a full session with an allow-list of underscored tool names (dots become underscores in Claude Code):

   ```text
   claude -p "Use the midigenesis tools: open a session, list projects, open the first one, summarize it, regenerate the lead in bars 1-4 as a candidate, compare it with the original, transpose the bass of the candidate up two semitones, export the revision as MIDI and report its SHA-256, then close the session." --allowedTools "mcp__midigenesis__workspace_open_session,mcp__midigenesis__workspace_list_projects,mcp__midigenesis__workspace_open_project,mcp__midigenesis__score_summary,mcp__midigenesis__generator_apply,mcp__midigenesis__evaluate_compare,mcp__midigenesis__edit_apply,mcp__midigenesis__export_midi,mcp__midigenesis__workspace_close_session" --output-format json
   ```

3. Store the JSON result as a new file under `.autonomy/evidence/MG-201/real-client-session/` (never overwrite the existing one)
   with the client version, date and the owner's approval note. Nothing is written to the workspace by the server: candidates and
   exports live in the session and are returned as content.

### Manual recipe: Claude Desktop (documented only)

1. `midigenesis_mcp --print-config claude-desktop --root <dir> --grant candidate.write --grant export.render`; merge the printed
   entry into `%APPDATA%\Claude\claude_desktop_config.json` (Settings > Developer > Edit Config), fully quit and restart Desktop.
2. In a conversation, ask for the same steps as above; Desktop asks for approval of each tool call.
3. Server stderr is in `%APPDATA%\Claude\logs\mcp-server-midigenesis.log`. Record the outcome as new evidence; until then no
   Desktop claim is made.
