# MCP server: setup and reference

What this is: the setup and reference page for the two local MCP servers that let an assistant program call
MidiGenesis tools.
How to run it: build the Release preset, then add the server to your MCP host as shown in the setup section below.

MidiGenesis ships two local MCP servers. An MCP host such as Claude Code or Claude Desktop starts them and calls their
musical tools; MidiGenesis itself contacts no model through them.

| Server | What the host can do |
|---|---|
| `midigenesis_mcp` | Read, analyse, generate and (with grants) build candidates in workspace projects under the roots you name |
| `midigenesis_ws_mcp` | Read one song workspace; with `--grant-propose` store proposals in it; with `--grant-merge BRANCH` change that branch |

`midigenesis_mcp` is a local stdio server (newline-delimited JSON-RPC on stdin and stdout, logs on stderr). It opens no
socket, has no shell, file-system or network tools, and reads only the workspace roots named with `--root` and, for
`memory.check`, the memory folder named with `--memory-root` (else the folder in `MG_ROOT`).
It opens only song plans (`.mgl`). A plan made from an imported file with `mgl decompile` no longer carries the note that
it was imported, so this server cannot ask you to confirm that you may send it (MG-4320 will add that note). A song workspace
served by `midigenesis_ws_mcp` does ask: an imported song is served only with `--send-rights-confirmed`. It takes a song made
from such a plan, or from a chart that `midigenesis chart-import` made, as your own and does not ask.

```console mg-verify
$ midigenesis_mcp --version
midigenesis_mcp ...
$ midigenesis_mcp --help
usage: midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--memory-root DIR] [--grant candidate.write] [--grant export.render]
...
```

The server currently registers <!--count:mcp-tools-->104 tools (counted from its own `tools/list` answer by the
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

Installing the copy is a step you do yourself; no test runs it.

### Connection readiness

`--print-config` ends with a "Connection readiness" list of four steps: 1 install a copy outside the build tree,
2 register with the host, 3 restart or reload the host, 4 confirm the handshake. Each step has a state in brackets:
`ready`, `action needed` (step 1 when the executable lies in a build tree), `to do by you` (steps 2 and 3) or
`not observed`. Step 4 is always `not observed`: the server never connects to a host, so only you can see the handshake
(`claude mcp list` shows the server connected, or the server's tools appear in Claude Desktop). Feature MG-2367;
test `backlog.r8_094.ac01`.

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

## Review a chart section

Use the read-only `mgl.read` tools with the same original source throughout.
In this example `original` holds the exact UTF-8 chart text. Each call returns
the structured tool result. The lane code `EP` selects electric piano.

```text
input = {source: original, dialect: "funk", lane: "EP", section: 1}
part = call("chart.extract", input)
request = part.request
request.source = original
candidate = call("chart.write", request)
check = call("chart.check", {source: candidate.source, dialect: "funk"})
analysis = call("chart.analyze", {source: candidate.source, dialect: "funk", lead_lane: "EP", weights: "funk"})
```

For notes crossing a section edge, pass `boundary_policy: "preserve"` to
`chart.extract`. Keep `request.locked_notes` in absolute ticks unchanged.
Only `request.notes` uses editable section-relative ticks. Omitting the
policy keeps strict refusal. If readback fails, leave the source unchanged.

For an explicit pitch change on the untouched extraction, add one field to
`chart.write`: `transpose` (semitones), `transpose_degrees` (declared scale
steps), or `pitch_range` (inclusive low and high MIDI pitches, octave shifts).
Optional `note_indices: [1,3]` selects the first and third editable notes.
The default selects all editable notes. Locked notes stay outside the list.

To hear a candidate, call `chart.export_midi` with `source` and `dialect`
(optional `credit`). It returns the Standard MIDI File as `base64` with
`source_sha256` and `midi_sha256`, the same bytes as `midigenesis midi-export`.

To start a chart from a MIDI song, call `chart.import_midi` with `midi_base64`
(optional `dialect`). It returns `chart`, `chart_sha256` and the `mg.chart.import/1`
`report`, the same as `midigenesis chart-import` (MG-3714). The MIDI file can be up to about
384 KiB, because the arguments of one call can hold 524288 bytes. The tool's own description says
768 KiB, but a larger file than 384 KiB is refused with `mcp.quota.arguments_too_large`. Use
`midigenesis chart-import` for it.

The returned chart can be up to 1 MiB; a larger one is refused with `chart.import.too_large`. The other
chart tools take at most 262144 characters of chart text. Use the command line for a longer chart.

These tools have no section of their own on this page. The [tool catalog](../../tests/resources/generated/mcp/tool-catalog.md)
lists their arguments.

| Tool | What it is for | Grant |
|---|---|---|
| `chart.identity_check` | Checks that an edited chart keeps the parts of the original that you name | `mgl.read` |
| `chart.headroom` | Shows which measured values keep a chart from a higher CHART score, and where | `mgl.read` |
| `chart.format_preview` | Shows how the chart text would look in its standard form; changes nothing | `mgl.read` |
| `chart.from_score` | Gives the chart text of the song in the workspace, with your later edits | `mgl.read` |
| `chart.patch` | Prepares a change of one pattern or section for you to apply; never applies it | `candidate.write`, `score.read` |
| `mgl.lint` | Checks an MGL plan for musical problems before it is compiled | `mgl.read` |
| `mgl.registers` | Suggests pitch ranges for the tracks of a plan so that they collide less | `mgl.read` |
| `mgl.grammar` | Gives the MGL grammar, or explains one error code | `mgl.read` |
| `plan.replay` | Compiles a recorded plan again and compares the MIDI fingerprint | `mgl.read` |
| `recipe.list`, `recipe.describe`, `recipe.validate` | List, show and check the built-in recipes for a first sketch | `catalog.read` |
| `score.screen` | Looks for passages that are nearly the same as melodies you give it. A melody can state its ticks per quarter note (`ppq`, 1 to 32767); 480 is assumed when it is left out, and the report says so. `mode` chooses the notes: `top` (the highest line of each track, the default), `all_voice` (also every voice) or `combined` (all tracks together, also inner voices) | `score.read`, `workspace.session` |
| `evaluate.critique_support` | Marks which statements of a critique the measured values support | `score.read` |

Every chart tool takes its chart text, notes and reference MIDI inline and
refuses any path field. The CLI reads and writes the files the person names.
The pairs, their shared refusal codes and the known differences are listed in
`src/mcp/cli_parity.cpp` and checked by `mcp.chart_cli_parity`.

Experiment runs are reached over the review stdio server (`morph_stdio.py`), not
the main registry: `chart.experiment` with `action` `run`, `start`, `status`,
`cancel` or `resume`. An `mg.experiment.controller/1` plan runs through the same
lifecycle controller as `midigenesis lifecycle run` (MG-3629), names the run by
its opaque `run_id` and never moves a pointer. See the
[experiment lifecycle CLI](../cli/README.md#experiment-lifecycle-replay-cache-and-report)
for plans, observations, credit and the report.

For a single read-only performance proposal, call `chart.morph` with
`{"catalog":true}` to inspect compatibility (unchanged by the versioned
snapshot: `midigenesis catalog --metadata` and `tests/catalog/metadata.json`
carry the same IDs with units, bounds and surfaces, schema version 1). For an edit, supply the
intact extraction request, the original source and a `morph` object.
For example, `{"strategy":"ex_accent_shaping","seed":7,"indices":[1]}`
selects only the first interior attack. Use `changes` for explicit note
overrides. See the [offline batch CLI](../cli/README.md#compare-supplied-edits-offline)
to evaluate a list. The MCP call itself produces one proposal.

The `accepts_shape_notes` field of `generator.describe` identifies existing-part
strategies. Check `enabled` independently. The four fields in `part.request.notes`
fit `shape_notes` without conversion. The enclosing context is read-only.
Use the request as returned to prove the unedited round trip. For revisions,
review the complete note array and retain both hashes. The result is inline
source. Reject by discarding it. For a workspace, compare the current revision
and use the existing scoped patch and human approval flow. Neither operation
writes to the project. See [CLI chart workflow](../cli/README.md#write-or-revise-mg-chart-source)
for new source, timing, isolated export and MIDI readback.

`memory.check` answers whether a question may run on a title under the
rotation rule, with the same result as `midigenesis memory check`. It
reads the server's own memory folder (`midigenesis_mcp --memory-root DIR`,
else `MG_ROOT`); the client never names a folder. It changes nothing. When it finds an
earlier question on the title, it gives back that question with your observation and reason in full.

## Grants and permissions

Default grants are read only: reading, previews, inspection and opening or closing sessions work; nothing is written.
You add grants when you register the server. These two are for `midigenesis_mcp`; the grants of `midigenesis_ws_mcp` are under
[Workspace server](#workspace-server):

- `--grant candidate.write` lets tools build temporary in-memory candidates (candidate writes, edits and their undo,
  `*.apply` tools, `evolve.search`).
- `--grant export.render` lets export tools return MIDI, MusicXML or audio previews as content.

**What an assistant can read.** With the default grants, a connected assistant can read titles, real track names and all notes
of the songs you give it access to. MidiGenesis does not ask you first and does not show you the text. What the assistant sends
on, for example to the provider of its model, is decided by its own program. What the studio's own AI actions send is in the
[privacy guide](../guides/privacy-security.md#what-is-sent-and-what-is-not).

### Songs with private parts

A person can mark parts of a song private ([how, and what it does not protect](../guides/privacy-security.md#private-parts)). An
assistant gets nothing from such a song through these servers:

- `midigenesis_ws_mcp`: every tool that can hold song content is refused, and so are the resources of the song. The answer is always
  `private.refused: This isn't available for this song.` It does not say what is marked.
- `midigenesis_mcp`: a plan file that was written from such a song is missing from `workspace.list_projects`, and
  `workspace.open_project` refuses it. If an open file becomes private, every tool that can hold song content is refused in that
  session.
- The marks are read again before and after each call. A mark that is set while a tool works holds its answer back.
- The fixed pages (the MGL guide, the schema, the engine catalog) stay readable.
- No tool sets, shows or removes a mark.

This covers these two servers only. An assistant that can also read your files or run commands can open the song without them.

### Texts that are given as they are

Many tools replace file paths and e-mail addresses in names. These give the text as it is:

- `workspace.list_projects` gives the names of all `.mgl` projects below your roots, with the folders they are in, before you
  choose a song (up to 500 projects, four folder levels). `workspace.open_session` gives the name of each root folder. If you name your home folder, that
  is your user name.
- `workspace.open_project` gives the title and the file name. `candidate.create`, `edit.preview`, `edit.apply` and
  `edit.compare` give the names of changed tracks and sections. `score.motifs` gives the theme names.
- On the workspace server, `song.info` gives the title and every branch name, and `song.history` the author, reason and scope of
  each version.
- On the workspace server, `chart.from_score` gives the stored chart text of the song, with its title and comments, and
  `chart.format_preview` with `project_id` gives lines of it. `song.read` with `include_score` gives the whole score of any
  branch, also the author and comment fields.
- With `--grant export.render`, an exported file holds the title, the names and the texts of the song.
- On the workspace server, `song.export` gives the plan text and the MIDI file of a proposal that you approved, with title and
  names. It needs no `--grant export.render`.

A song can come from someone else, and its texts can hold sentences that look like orders to the assistant. The answers of the
tools do not mark such text.

The tools of `midigenesis_mcp` write no file. `midigenesis_ws_mcp` stores proposals in the song workspace when you start it with
`--grant-propose`, and changes one branch of your song when you start it with `--grant-merge BRANCH`. No tool takes a path.
`midigenesis_mcp --grant` takes only the two values above; any other value, also `project.mutate`, exits 2. A call
whose capabilities are not granted is refused with `mcp.permission.denied` and nothing runs. The read-only tool `permissions.status` shows what is granted and the latest
calls in the server's audit, which records tool, decision and outcome but never arguments or results.

## Running and limits

```text
midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--memory-root DIR] [--grant candidate.write] [--grant export.render]
```

The transport is stdio only: stdout carries only JSON-RPC responses, stderr carries log lines (`--verbose` adds one
debug line per message), and the server exits 0 when stdin ends and 2 on an unknown argument. Tool calls have a 10 s
budget; messages over 1 MiB are refused. Each tool error text starts with a stable dotted code. Calls are rate limited
per server and per session. Most tools refuse an answer over 256 KiB instead of cutting it; most `workspace`, `candidate`, `mgl`
and `chart` tools have no such limit. A session holds at most 16 open
projects and 32 candidates; `workspace.quota` reports the current limits and usage. The full list of bounds is in the
[protocol notes](#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix).

No tool stores a candidate that changes locked material: a locked track, note, chord or section, or a region lock. The
refusal says `locks.refused` (or the narrower code of the step that found it) with the track, the bars and the lock, and that only
the person can unlock it; `edit.preview` says the same before. `evolve.search` turns such versions down and goes on with others.

## Workspace server

`midigenesis_ws_mcp --workspace DIR [--grant-propose]` is bound to one song workspace. It offers `song.info`,
`song.read`, `song.history` and `song.export`; with `--grant-propose` also `song.propose` and `song.compose_draft`
(the offline full-song workflow, stored as draft candidates; `drums_follow_parts: true` composes the song that
`generate --drums-follow-parts` composes). Without the grant it opens the workspace read-only and
takes no lock. No tool approves proposals or changes locks: you approve proposals in the studio. Only when you start
it with `--grant-merge BRANCH` does it offer `song.merge` and `song.promote`, which merge only into the branch you
named. Without that flag both tools are missing.

**What `--grant-merge` allows.** MidiGenesis does not ask you again before each merge. With `--grant-merge main` alone, the
assistant can already merge every branch and every stored proposal of this song into the main version, also those that you have
not approved or seen. With `--grant-propose` as well, it can also write new proposals and merge them. Locked parts and conflicts
are still refused. The history names you as the author; only the label of the version says "(MCP, launch grant)". The earlier versions
stay in the history. Name a branch for trying things out, not `main`, unless you want exactly this.

`mgl.compile_candidate` with `base_revision` and `chart.patch` also store proposals with `--grant-propose`. Without it they are in
the tool list, but every call is refused. `chart.from_score`, `chart.format_preview`, `evaluate.gate` and
`evaluate.critique_support` can read the song of this server too. The server takes no `--root`, so `workspace.list_projects`
finds no project.

On a damaged song (MG-4384) every tool that writes to it (the song tools, `mgl.compile_candidate` with `base_revision`
and `chart.patch`) is refused with the code and words that `midigenesis_ws` gives, followed by "Nothing was run.".
The tools that change only a copy in memory (the candidate tools and the session tools such as `workspace.open_session`)
are refused too, although they store nothing in the song. Reading still works, and `song.info` names the damage in `saving_stopped`.

A whole score over 256 KiB cannot be read with `song.read`: the call is refused, and this tool has no pages. See also the [workspace command line](../cli/README.md#midigenesis_ws-commands).

An assistant can refine the song without sending it back as text:

1. `workspace.open_session`, then `workspace.list_projects`: the entry with `root_id` `song` is your song as it is now.
2. `workspace.open_project` with that entry, then for example `evolve.refine_keep`, which keeps a `candidate_id`.
3. `song.propose` with `base_revision` (from `song.read`), `session_id` and `candidate_id` instead of `score`.

A score sent as text can say which version it was made from: `made_from`, the revision token that came with it. When the song has
changed since, the proposal is refused (`ws.service.stale`) and the newer notes that the score lacks are named, also when
`base_revision` is the newest token. `mgl.compile_candidate` takes `made_from` with `base_revision` in the same way.

The proposal is refused, and nothing is stored, when the song changed after it was opened or when locked material would
change (`ws.service.stale`, `ws.service.locked`), and when the id is unknown, discarded, from another session or made from
other music. The session is only in memory: a candidate that is not proposed is gone when the server stops.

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
| `tools/call` result refused as too large | most tools refuse results over 256 KiB; ask for a smaller page if the tool has `offset` and `limit`. `song.read` and the exports have none |

More detail: [registering the server](#reference-registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop) and the full
[protocol notes](#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix).

## Reference: Registering the MidiGenesis MCP server with Claude Code and Claude Desktop

Feature MG-198. Generator: `midigenesis_mcp --print-config` (`include/midigenesis/mcp/host_config.h`). Tests:
`test_mcp_host_config`, `mcp.print_config`, `mcp.print_config_refused`, `core.mcp_standalone` (MG-198 step). Protocol pin and
compatibility matrix: [protocol.md](#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix). End-to-end session and recipes: [MCP end-to-end: compose, analyze, revise and export through the server](#mcp-end-to-end-compose-analyze-revise-and-export-through-the-server) (MG-201).

The generator only **prints** configuration. It never edits a host configuration file; you paste or merge the output yourself.

### Evidence: observed vs documented

| Host | Status | Evidence |
|---|---|---|
| Claude Code 2.1.312 (headless, Windows) | **observed handshake and tool calls**, 2026-11-30, by the owner: local scope, server started from `%LOCALAPPDATA%\MidiGenesis\mcp\midigenesis_mcp.exe --root %LOCALAPPDATA%\MidiGenesis\mcp-workspace`; six read-only tools called (open session, list projects, open project, score summary, metrics catalog, close session) | `tests/fixtures/records/MG-201/real-client-session/claude-code-session.json` |
| Claude Desktop (Windows) | **documented only**: no handshake observed in this project; everything below about Desktop comes from the official page (H2) | none |

### Official sources (read on the development machine, accessed 2026-11-30)

| Ref | Page | Facts used |
|---|---|---|
| H1 | https://code.claude.com/docs/en/mcp | `claude mcp add [options] <name> -- <command> [args...]` (everything after `--` goes to the server untouched); `--transport stdio`; `--scope local` (default; this project only; stored in `~/.claude.json` under the project path), `project` (`.mcp.json` in the project root, shared; interactive sessions ask for approval first; `claude mcp reset-project-choices`), `user` (all projects, `~/.claude.json`); a `.mcp.json` entry without `type` is a stdio server; `${VAR}` / `${VAR:-default}` expansion in `command`, `args`, `env`; `claude mcp list` (health), `claude mcp get NAME`, `claude mcp remove NAME`; `MCP_TIMEOUT` (startup), `MCP_TOOL_TIMEOUT` and per-server `timeout`; on Windows Claude Code closes stdin, then ends the process tree 300 ms later; tool full names `mcp__<server>__<tool>` (tools whose full name exceeds 128 characters are left out); `mcp__<server>` in a permission rule covers all its tools; output warning above 10,000 tokens, `MAX_MCP_OUTPUT_TOKENS`, successful text results over 50,000 characters saved to a file; stdio servers that take over 3 s to start should be run as an installed program. |
| H2 | https://modelcontextprotocol.io/docs/develop/connect-local-servers | Claude Desktop: Settings > Developer > Edit Config creates or opens `%APPDATA%\Claude\claude_desktop_config.json` (Windows); `mcpServers` -> name -> `command`, `args`, optional `env`; Windows paths with doubled backslashes; paths must be absolute; fully quit and restart Desktop after saving; logs in `%APPDATA%\Claude\logs`: `mcp.log` (connections) and `mcp-server-SERVERNAME.log` (the server's stderr). |

### Tool names in the host (observed)

Claude Code shows the server's tools to the model as `mcp__<server>__<tool>` with **every dot replaced by an underscore**:
`workspace.open_session` becomes `mcp__midigenesis__workspace_open_session`. The official page states this replacement for
plugin servers; for a directly registered server it was observed on 2026-11-30 (an allow-list with dotted names was denied by the
client; the underscored names worked). Use the underscored names in `--allowedTools`, in `permissions.allow` of Claude Code
settings, and in instructions you give the model. `mcp__midigenesis` allows every tool of the server. `--print-config` prints the
list of tools that run under the default grants in this form (generated from the registry, never hand-written).

### 1. Install a copy outside the build tree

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

### 2. Print the configuration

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

### 3a. Claude Code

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

### 3b. Claude Desktop (documented only)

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

### Grants and safety

Default grants are read only (MG-196). `--grant candidate.write` lets tools build in-memory candidates; `--grant export.render`
lets export tools return MIDI/MusicXML/audio previews as content. The tools of this server write no file, no tool accepts a
path, and `--grant` refuses `project.mutate`. The workspace server is different; see [Workspace server](#workspace-server).

### Troubleshooting

| Symptom | Cause and fix |
|---|---|
| `claude mcp list` shows "Failed to connect" | run the printed command line yourself with `--version`; check absolute paths; see `claude mcp get midigenesis` |
| Health check hangs (servers before 2026-11-30) | the server answered only at end of input; fixed (CTest `mcp.stdio_interactive`); reinstall the copy |
| Allowed tools are still denied | use underscored names (`mcp__midigenesis__score_summary`), not dotted ones |
| Rebuild fails with "cannot open file ... midigenesis_mcp.exe" | a host runs the build-tree executable; register an installed copy |
| Desktop does not show the server | JSON syntax, absolute paths, full restart; read `mcp.log` |
| `tools/call` result refused as too large | most tools refuse results over 256 KiB; ask for a smaller page if the tool has `offset` and `limit`. `song.read` and the exports have none |

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

### API and MCP setup

MidiGenesis composes offline with its own engines. Two optional integrations connect it to language models;
both are off until you turn them on, and neither is needed for anything in the [tutorial](../guides/quickstart.md#reference-tutorial-your-first-song).

| Integration | Direction | Where it is configured | Reference |
|---|---|---|---|
| Model providers (Claude over the official API, a local OpenAI-compatible server such as LM Studio, approved compatible HTTPS hosts) | MidiGenesis studio calls a model | Studio, **File > Connect AI...**; advanced settings in *AI providers > Setup* (the Models panel, *View > Panels > Models*) | [provider operations](../guides/ai-composer.md#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit), [security](../guides/privacy-security.md) |
| MCP server `midigenesis_mcp` | An MCP host (for example Claude Desktop or Claude Code) calls MidiGenesis tools | The host's MCP configuration | [MCP protocol pin and tools](#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix) |
| MCP server `midigenesis_ws_mcp` | An MCP host reads one song workspace and, with `--grant-propose`, proposes changes to it | The host's MCP configuration | [workspace command line](../cli/README.md#reference-song-workspace-command-line) |

Mocks are used in automated tests only and are never reported as real model results. A recorded real run with a
provider is owner-run validation (MG-181: one owner-approved run with Claude and with a local Qwen model recorded).

#### Model providers (studio)

1. **Connect in one step.** **File > Connect AI...** connects Claude with only your API key, or offers a model
   running on this computer; nothing is sent until you agree
   ([connect Claude in one step](../guides/ai-composer.md#connect-claude-in-one-step-mg-587)). The steps below are the
   advanced path.
2. **Network mode.** Networking is off by default. In *AI providers > Setup* (the Models panel) choose *Local only
   (this machine)* (a server on this computer, for example LM Studio) or *Approved remote providers (HTTPS
   allowlist)* (HTTPS hosts on the allowlist, for example the Claude API). Nothing is contacted when you only enter a URL. See [security](../guides/privacy-security.md#defaults).
3. **Claude.** Store an API key in Windows Credential Manager from the same panel, or load a key file you keep
   outside version control ([key files](../guides/ai-composer.md#claude-api-keys-from-a-key-file-mg-169mg-172-amendment)).
   Keys are shown masked and redacted from every log. Each destination and model asks for consent before the first
   request.
4. **Local model.** Any OpenAI-compatible server on this computer works. For LM Studio, start its server and choose
   the LM Studio preset ([local models with LM Studio](../guides/ai-composer.md#local-models-with-lm-studio-mg-178)). A
   local server needs no consent and no key. Tested example: `qwen/qwen3.8-27b` in LM Studio (MG-128, MG-181);
   license Apache-2.0 as stated on its official model card, <https://huggingface.co/Qwen/Qwen3.8-27B>.
5. **Budgets and limits.** Requests are limited by time, tokens, rate and cost; see
   [cost and rate budget](../guides/ai-composer.md#cost-and-rate-budget-mg-176) and
   [resilience](../guides/ai-composer.md#provider-resilience-mg-177). A provider is never used as a silent fallback.
6. **Privacy and audit.** What is sent, retained and logged is described in
   [privacy and retention](../guides/ai-composer.md#privacy-and-retention-mg-179) and
   [session audit and replay](../guides/ai-composer.md#session-audit-and-replay-mg-180).

The command-line tool never contacts a model: `generate --prompt` uses the offline rule-based planner and reports
`engine=algorithmic` ([engines guide](../guides/engines.md#prompts)).

#### MCP server

`midigenesis_mcp` is a local stdio server (newline-delimited JSON-RPC on stdin and stdout, logs on stderr). It opens no
socket, has no shell, file-system or network tools, and reads only the workspace roots named with `--root` and, for
`memory.check`, the memory folder named with `--memory-root` (else the folder in `MG_ROOT`).

```console mg-verify
$ midigenesis_mcp --version
midigenesis_mcp ...
$ midigenesis_mcp --help
usage: midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--memory-root DIR] [--grant candidate.write] [--grant export.render]
...
```

The server currently registers <!--count:mcp-tools-->104 tools (counted from its own `tools/list` answer by the
documentation checker). Tools that change a project or write candidates need `--grant candidate.write`; rendering
and export need `--grant export.render`. Every tool, its capabilities and its side-effect class are listed in
[the protocol page](#tools-mg-183).

**Registering the server in a host.** Use absolute paths and a dedicated workspace folder; the recipe for Claude
Desktop and Claude Code is in [registering the server](#reference-registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop).
`midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop|all` prints the host configuration for you
(MG-198); tool bounds and quotas, the tool-count target and an end-to-end session are described in
[the protocol page](#bounds-quotas-and-fuzzing-mg-199).

#### Status

- The role profiles (MG-203..MG-217), agent coordination, critique iteration, context compression and the composer
  session UI (MG-218..MG-221), the provider studio and the composer workbench (MG-292, MG-293) have passed their gates.
- One owner-approved real provider smoke run (MG-181) and the cloud integration regression (MG-298) have passed.

### MCP end-to-end: compose, analyze, revise and export through the server

Feature MG-201. Host setup: [host-configuration.md](#reference-registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop). Protocol and bounds: [protocol.md](#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix).

#### Two kinds of evidence, kept apart

| Kind | What it proves | Where | How often |
|---|---|---|---|
| Scripted protocol client (no model) | The server side of a full session works: a host process keeps stdin open and drives compose, analyze, revise and export steps in the legacy era (2025-11-25, after `initialize`) and then in the modern era (2026-07-28, per-request metadata) on the same process; the server answers each request in turn, exports are returned as content, the workspace is unchanged, stdout carries only JSON-RPC, and the server exits 0 at end of input | CTest `mcp.end_to_end` (`tests/scripts/mcp_end_to_end.cpp`). It prints its steps and keeps no file; the program writes a transcript when a file name is given after the server's path, and the `automated-session/transcript.json` of the first runs is such a file | every gate, like `mcp.stdio_interactive`; no Python is needed |
| Real Claude client | A real host connects to the installed server, sees the tools with host-side names, and a model calls them | `tests/fixtures/records/MG-201/real-client-session/claude-code-session.json`: Claude Code 2.1.312, headless, 2026-11-30, run by the owner with his signed-in account; six read-only tools (open session, list projects, open project, score summary, metrics catalog, close session) | once, by the owner; repeat with the recipe below |

The real-client file is never edited by tooling. Its SHA-256 (computed with carriage returns removed) is
`d322560ca85d63383c71ed2d26d5446a1dda406c189e7856e1a340caa528bf13`; `core.mcp_standalone` (MG-201 step) fails if it changes.

Claude Desktop: no session was observed in this project; the Desktop recipe below is **documented only** (official page S125).

#### The scripted session (CTest `mcp.end_to_end`)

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

#### Manual recipe: Claude Code (observed host)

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

#### Manual recipe: Claude Desktop (documented only)

1. `midigenesis_mcp --print-config claude-desktop --root <dir> --grant candidate.write --grant export.render`; merge the printed
   entry into `%APPDATA%\Claude\claude_desktop_config.json` (Settings > Developer > Edit Config), fully quit and restart Desktop.
2. In a conversation, ask for the same steps as above; Desktop asks for approval of each tool call.
3. Server stderr is in `%APPDATA%\Claude\logs\mcp-server-midigenesis.log`. Record the outcome as new evidence; until then no
   Desktop claim is made.

## Reference: MidiGenesis MCP protocol pin and compatibility matrix

Feature MG-182 (research), consumed by MG-183..MG-201. Product constant: `mg::mcp::supportedRevisions()` in
`include/midigenesis/mcp/protocol.h`. Tests `test_mcp_protocol` and `core.mcp_standalone` check that the list below equals the
constant and run the oracle `tests/fixtures/mcp/version_cases.json`.

Supported revisions: `2026-07-28`, `2025-11-25`

- `2026-07-28` is the **modern** revision: no handshake; every request carries its version in
  `_meta["io.modelcontextprotocol/protocolVersion"]`; `server/discover` is mandatory.
- `2025-11-25` is the newest **legacy** revision: an `initialize` request opens the stdio process in legacy semantics.
- The server is **dual-era** in the specification's sense. Older legacy revisions (2025-06-18, 2025-03-26, 2024-11-05) are
  not served; a legacy `initialize` naming them is answered with `2025-11-25` and the client decides whether to continue.

Transport: **stdio only** — newline-delimited UTF-8 JSON-RPC 2.0, one message per line, stdout carries nothing but protocol
messages, diagnostics go to stderr, the server exits on stdin end-of-file. There is no HTTP, Streamable HTTP, SSE or
WebSocket transport and no listening socket (ADR 0005; `mg_repo_check threat-model` forbids sockets and process launches in
`src/mcp`). JSON-RPC batches (arrays) are refused with `-32600`.

### Official sources (accessed 2026-11-30, development machine only)

| Ref | Page | Facts relied on |
|---|---|---|
| P1 | https://modelcontextprotocol.io/specification/latest | `latest` is revision 2026-07-28; schema source of truth `schema/2026-07-28/schema.ts`; JSON-RPC 2.0; stateless requests. |
| P2 | https://modelcontextprotocol.io/specification/2026-07-28/basic/lifecycle (Versioning and Compatibility) | Modern/legacy/dual-era terminology; per-request version; unsupported version → `-32022` "Unsupported protocol version" with `data.supported` and `data.requested`; `server/discover` mandatory; dual-era server serves legacy after `initialize` (scoped to the stdio process) and modern `_meta` requests statelessly; official 9-row era matrix. |
| P3 | https://modelcontextprotocol.io/specification/2026-07-28/basic/index | ids string or integer, never null; notifications get no response; results carry `resultType` (`complete`); error codes `-32700`, `-32600..-32603`, MCP `-32020` HeaderMismatch, `-32021` MissingRequiredClientCapability, `-32022` UnsupportedProtocolVersion; `-32000..-32019` legacy (SHOULD NOT use); `-32002`, `-32042` MUST NOT be emitted; required `_meta` keys `io.modelcontextprotocol/protocolVersion` and `io.modelcontextprotocol/clientCapabilities` (missing → `-32602`); result `_meta["io.modelcontextprotocol/serverInfo"]` SHOULD be sent; JSON Schema default dialect 2020-12, no network `$ref` dereferencing, bounded composition keywords. |
| P4 | https://modelcontextprotocol.io/specification/2026-07-28/server/discover | `server/discover` takes only `_meta`; result `supportedVersions`, `capabilities`, `_meta` serverInfo, optional `instructions`. |
| P5 | https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/stdio | newline-delimited messages without embedded newlines; nothing but MCP messages on stdout; stderr logging allowed; server never writes requests; exit promptly at the end of stdin; dual-era clients probe with `server/discover`, fall back to `initialize` on any non-modern error. |
| P6 | https://modelcontextprotocol.io/specification/2026-07-28/server/tools | `tools` capability; `tools/list` deterministic order, not varying per connection; Tool `name`, `title`, `description`, `inputSchema` (object schema, never null), `outputSchema`, `annotations`; names 1..128 chars of `[A-Za-z0-9_.-]`, unique; `tools/call` result `content`, `structuredContent` (conforms to `outputSchema`, also serialized as text), `isError`; unknown tool → JSON-RPC error `-32602`; input validation failures → `isError: true`; stateful tools use opaque high-entropy handles with bounded lifetime; servers validate inputs, rate limit, sanitize outputs. |
| P7 | https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle | `initialize` (`protocolVersion`, `capabilities`, `clientInfo`) → (`protocolVersion`, `capabilities`, `serverInfo`, `instructions`); `notifications/initialized`; only pings before initialization; negotiation: same version if supported, else another supported (SHOULD be latest). |
| P8 | https://modelcontextprotocol.io/specification/2025-11-25/server/tools | legacy tool shapes (no `resultType`); `structuredContent` is an object. |
| P9 | https://code.claude.com/docs/en/mcp | Claude Code `claude mcp add [options] <name> -- <command> [args...]`, `--transport stdio`, scopes local/project/user, project scope in `.mcp.json` (`mcpServers` → `command`, `args`, `env`); `MCP_TIMEOUT`; tool output warning at 10,000 tokens, default `MAX_MCP_OUTPUT_TOKENS` 25,000, text results over 50,000 characters saved to a file; v1 client runtime (MCP TypeScript SDK 1.x, legacy revisions) and v2 runtime (SDK 2.0, adds 2026-07-28, used with servers that support it), selected per session / `MCP_SDK_GENERATION`. |
| P10 | https://modelcontextprotocol.io/docs/develop/connect-local-servers | Claude Desktop config `%APPDATA%\Claude\claude_desktop_config.json`, `mcpServers` → `command`, `args`, `env`; restart Desktop after edits; logs `%APPDATA%\Claude\logs\mcp.log` and `mcp-server-SERVERNAME.log` (server stderr). |
| P11 | https://modelcontextprotocol.io/specification/2026-07-28/server/resources (MG-197) | `resources` capability (optional `listChanged`, `subscribe` via `subscriptions/listen`); `resources/list`, `resources/read` (`contents` of `{uri, mimeType, text|blob}`), `resources/templates/list` (RFC 6570 `uriTemplate`); Resource fields `uri`, `name`, `title`, `description`, `mimeType`, `size`; list MUST NOT vary per connection; unknown resource MUST be `-32602` (clients SHOULD also accept `-32002`); custom URI schemes per RFC 3986; servers MUST validate URIs. |
| P12 | https://modelcontextprotocol.io/specification/2026-07-28/server/prompts (MG-197) | `prompts` capability (optional `listChanged`); `prompts/list`, `prompts/get` (`name`, `arguments`) -> `description`, `messages` (`role` user/assistant; text, image, audio, `resource_link`, embedded `resource`); invalid name or missing required argument `-32602`; servers MUST validate prompt inputs and outputs against injection. |
| P13 | https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching (MG-197) | complete results of `server/discover`, `tools/list`, `prompts/list`, `resources/list`, `resources/templates/list`, `resources/read` MUST carry `ttlMs` (>= 0) and `cacheScope` (`public`/`private`). |
| P14 | https://modelcontextprotocol.io/specification/2025-11-25/server/resources (MG-197) | same methods without `resultType`/caching; `resources/subscribe`; "Resource not found" SHOULD be `-32002`. |
| P15 | https://modelcontextprotocol.io/specification/2025-11-25/server/prompts (MG-197) | same prompt shapes; `-32602` for invalid name and missing arguments; input/output validation against injection. |

Also: JSON-RPC 2.0 (https://www.jsonrpc.org/specification, register S077) and MCP security best practices (register S076).
The register entry S075 in `docs/lab/engineering/research/sources.json` records the same revision decision.

### Error-code policy

The server emits only `-32700` (parse error), `-32600` (invalid request: non-object, batch, bad id, wrong `jsonrpc`, missing
method, client responses), `-32601` (method not found), `-32602` (invalid params: missing modern metadata, bad `initialize`,
unknown tool), `-32603` (internal error) and `-32022` (unsupported protocol version; `data.requested` clipped to 64 bytes).
Tool input validation failures are tool results with `isError: true`, not protocol errors. Since MG-199 every tool error text starts with a typed code (see Bounds, quotas and fuzzing).

### Version selection

1. A request whose `params._meta` holds `io.modelcontextprotocol/protocolVersion` is **modern**: `2026-07-28` is served
   statelessly (missing or non-object `clientCapabilities` → `-32602`); any other value, including `2025-11-25`, → `-32022`.
2. `initialize` is **legacy**: a string `protocolVersion` is answered with `2025-11-25`; missing or non-string → `-32602`.
3. Otherwise, before a legacy `initialize`, requests other than `ping` → `-32602` with `data.supported`; after it they are
   served under `2025-11-25`.

### Compatibility matrix

"Tested" means an automated test in this repository exercises that exact client message shape and checks the outcome. Rows
about the real Claude applications are documented only, except row 11, which a real Claude Code session observed (MG-198/MG-201).

| # | Client (era / revision) | Expected outcome | Evidence |
|---|---|---|---|
| 1 | Modern, `2026-07-28` (`server/discover` probe or any request) | served at 2026-07-28 | tested: `test_mcp_protocol`, `core.mcp_standalone` (version_cases) |
| 2 | Modern, unknown revision (e.g. `1900-01-01`) | `-32022`, `supported` = both revisions, `requested` echoed | tested: same |
| 3 | Modern metadata naming legacy `2025-11-25` | `-32022` (legacy needs `initialize`) | tested: same |
| 4 | Modern, missing/invalid `clientCapabilities` | `-32602` | tested: same |
| 5 | Legacy `initialize` at `2025-11-25` | `2025-11-25` negotiated | tested: same |
| 6 | Legacy `initialize` at `2025-06-18` or `2024-11-05` | server offers `2025-11-25`; client may disconnect | tested: same |
| 7 | Legacy `initialize` with unknown string | server offers `2025-11-25` | tested: same |
| 8 | Any client sending a JSON-RPC batch | `-32600` | tested: same |
| 9 | Malformed envelopes (null/bool/fractional id, wrong `jsonrpc`, client response, non-object params, parse error) | `-32600` / `-32602` / `-32700`, invalid notifications silent | tested: same |
| 10 | Claude Code, v2 or v1 runtime | expected modern path (row 1) or legacy path (rows 5-7) | documented only (P9) for both client runtimes (v2: 2026-07-28; v1: legacy rows 5-7); the observed session (row 11) did not record the negotiated revision |
| 11 | Claude Code 2.1.312 (headless, Windows, 2026-11-30) | handshake, tools/list and six read-only tool calls served | **observed** by the owner: `tests/fixtures/records/MG-201/real-client-session/claude-code-session.json`; tool names reach the model with dots replaced by underscores (MG-198, [host-configuration.md](#reference-registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop)) |
| 12 | Claude Desktop (revision not documented) | expected legacy or modern path depending on its SDK | documented only (P10), no handshake observed |

Process-level rows (MG-184): the built `midigenesis_mcp` executable is run with stdin from a recorded session and stdout/stderr
captured separately (`tests/cmake/mcp_stdio_test.cmake`, fixtures `tests/fixtures/mcp/interop/`):

| # | Session (client shape) | Expected outcome | Evidence |
|---|---|---|---|
| 13 | Legacy 2025-11-25 client: `initialize`, `notifications/initialized`, `ping`, `tools/list`, `tools/call` (ok, invalid arguments, unknown tool), `notifications/cancelled`, `resources/list` (an unknown method before MG-197, served since), second `initialize` | 8 responses in order, golden-equal; logs only on stderr; exit 0 at the end of input | tested: `mcp.stdio_legacy`, `test_mcp_server` |
| 14 | Modern 2026-07-28 client: `server/discover`, `tools/list`, `tools/call` with trace context, unsupported revision, missing capabilities, missing metadata, `ping` | 7 responses, `resultType` + serverInfo `_meta`, `-32022`/`-32602` as above | tested: `mcp.stdio_modern`, `test_mcp_server` |
| 15 | Hostile input: garbage, truncated JSON, batch, null id, wrong `jsonrpc`, client response, invalid notification, escape sequences in arguments, non-object params, a 1.1 MiB line | 11 responses, server keeps serving after each, stdout stays pure | tested: `mcp.stdio_noise`; the checker itself rejects a stdout banner (`mcp.stdio_purity_negative`) |
| 16 | Legacy client then modern request on the same process | modern request served statelessly | tested: `test_mcp_server::modernVersionErrors` |
| 17 | Modern 2026-07-28 client using resources and prompts: discover, `resources/list`, `resources/templates/list`, `resources/read` (workflow, `file:` URI, unknown summary), `prompts/list`, `prompts/get` (injection attempt, missing argument, unknown prompt), `resources/subscribe`, cursor | 12 responses golden-equal; capabilities announced; caching hints; `-32602`/`-32601` refusals; injected marker escaped | tested: `mcp.stdio_resources`, `test_mcp_resources` (MG-197) |
| 18 | Legacy 2025-11-25 client using resources and prompts after `initialize` | same methods and shapes without `resultType` or caching hints; unknown resource `-32602` (deviation from the legacy SHOULD `-32002`, see Resources and prompts) | tested: `mcp.stdio_legacy` (`resources/list`), `test_mcp_resources::capabilitiesAnnouncedInBothEras` (MG-197) |
| 19 | Scripted host, both eras on one process, stdin kept open: compose, analyze, revise, export (MG-201) | 19 tool calls answered in turn; exports as content; workspace unchanged; exit 0 at end of input | tested: `mcp.end_to_end` ([MCP end-to-end: compose, analyze, revise and export through the server](#mcp-end-to-end-compose-analyze-revise-and-export-through-the-server)) |

### Running the server (MG-184)

`midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--memory-root DIR] [--grant candidate.write] [--grant export.render]` — stdio only. stdout carries only JSON-RPC responses (one per line,
flushed); stderr carries `midigenesis_mcp <level>: <text>` log lines (`--verbose` adds one debug line per message). The server
exits 0 when stdin reaches end of file (or stdout is closed by the client — not covered by an automated test) and 2 on an
unknown argument (usage on stderr, nothing on stdout). `--version` and `--help` print and exit without serving. Tool calls have
a 10 s budget; messages over 1 MiB are refused with `-32700` and the next line is served normally.

### Tools (MG-183)

Every tool is registered in `mg::mcp::ToolRegistry` (`include/midigenesis/mcp/tool_registry.h`) and exported as
`{"schema":"midigenesis.mcp-tool-registry","version":1,"tools":[...]}`, described by
[`tool-registry.schema.json`](tool-registry.schema.json) (tests validate every export against it).

- **Names**: 1..64 characters, `^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)*$` (a strict subset of the P6 recommendation), unique
  also when letter case is ignored; duplicates are refused (`mcp.registry.duplicate_name`) and the registry stays unchanged.
- **Capabilities** (closed set): `mgl.read`, `score.read`, `catalog.read`, `workspace.session`, `candidate.write`,
  `project.mutate`, `export.render` (MG-195), `audit.read` (MG-196). There is no shell, process, file-system, path or network capability; names or capabilities containing
  the segments `shell`, `exec`, `process`, `spawn`, `cmd`, `file`, `path`, `fs`, `dir`, `net`, `http`, `url`, `socket`,
  `download` and (MG-196) `credential`, `credentials`, `secret`, `secrets`, `password`, `passwd`, `token`, `tokens`, `apikey`,
  `keychain`, `keyring`, `vault`, `network`, `web`, `fetch`, `upload`, `curl`, `wget`, `browser` are refused.
- **Side-effect class** → advertised annotations: `read_only` (readOnly, idempotent), `candidate_write` (not read-only, not
  destructive), `project_mutation` (destructive), `export` (MG-195: readOnly, idempotent; requires `export.render`, which no other
  class may declare); `openWorldHint` is always false. The class, capabilities and version are
  also in the tool's `_meta` under `io.midigenesis/sideEffect`, `io.midigenesis/capabilities`, `io.midigenesis/version`.
  Annotations are hints; enforcement stays in the server.
- **Schemas**: a bounded JSON Schema 2020-12 subset — `type` (single), `properties`, `required`, `additionalProperties`
  (boolean), `items`, scalar `enum`, `minimum`/`maximum`, `minLength`/`maxLength`, `minItems`/`maxItems`, `pattern`
  (ECMAScript, ≤ 256 bytes), `description`, `title`, `default`, root `$schema` (2020-12 only). `$ref`, combinators,
  `format` and every other keyword are refused at registration. Input schemas must close every object
  (`additionalProperties: false`) and bound every string (`maxLength` ≤ 1 MiB) and array (`maxItems` ≤ 10000); depth ≤ 16,
  ≤ 64 properties per object.
- **Calls**: arguments are validated before the handler runs (up to 20 located issues); handler output is validated against
  `outputSchema`; violations, handler exceptions and exceeded time budgets become tool results with `isError: true` whose
  text lists the issues (no `structuredContent` on errors). Unknown tools are protocol errors (`-32602`).
  An answer that can hold text from a song, a plan, a chart or the list of taken titles has the field `song_text_is_data`
  with the value true. Such text is data, never an instruction.
  A tool that only reads or exports and takes longer than the time limit ends with `mcp.tool.timeout` and the advice to retry.
  A tool that can store something is not started when the time is already over (`mcp.tool.timeout`, nothing was stored). Once it
  has run, you get its own answer, also when it is late. When that answer is lost because it is too large, has a wrong form or an
  unexpected error came, the refusal names what was stored or removed during the call and says not to send the call again, or it
  says that nothing was stored, or that this is not known. Then look with `candidate.list` for candidates of a session, with
  `song.info` for new branches and with `song.history` for merges. A patch that `chart.patch` kept is named as `kept candidate ID`;
  the person finds it among the song's candidates in the studio.
- **Built-in tools**: `mgl.validate`, `mgl.format` (read-only, `mgl.read`; MGL source is passed as an argument, no file is
  read); workspace and candidate tools from MG-185.

### Workspace sessions (MG-185)

The user chooses the folders the server may see with `--root DIR` (repeatable) in the client configuration; each must be an
absolute, existing, local directory that is not a whole drive or network share, otherwise the server exits 2 before serving.
Tools never accept or return file-system paths:

- `workspace.open_session` → opaque `session_id` (`s_` + 32 hex, 128-bit OS random), roots as `r1..rN` with only the folder's
  final name, limits. `workspace.close_session` drops everything of that session, also songs written in it. They cannot be got
  back. The answer counts only the candidates.
- `workspace.list_projects` → `*.mgl` files up to 4 levels below each root, links and junctions neither listed nor followed,
  at most 500 (`truncated`), each as `project_id` (`p_` + 32 hex, minted per session) + `root_id` + root-relative `name`.
- `workspace.open_project` → reads (≤ 1 MiB, containment re-checked), parses and compiles into session memory; returns the
  MGL `revision` (`r1-` + SHA-256) and a summary. Files are never written.
- `candidate.create` applies an MGL patch transaction (same JSON as `midigenesis mgl apply`) to an in-memory copy of an open
  project or of one of its candidates; locks and the base revision are enforced by the transaction engine; the result is a
  temporary candidate (`c_` + 32 hex) with its revision and change summary. `candidate.list`, `candidate.discard`.
- Ids are valid only in the session that minted them: another session gets `mcp.workspace.unknown_*` errors for them, and the
  same file has different ids in different sessions. Limits: 8 sessions, 16 open projects and 32 candidates per session.
- Lock enforcement is the transaction engine's: tests lock a track in the session's score (as the studio does) and show
  `candidate.create` refused with `mgl.tx.locked_track`. Plan harmony `locks` are enforced by the engine for every harmony bar
  they cover, whether or not the harmony is realized as chord events (see the lock note under Harmony tools, MG-188).
- Workspace failures are tool errors (`isError: true`, text `mcp.workspace.<code>: <message>`) and never include an absolute
  path. Candidates live only in memory and vanish when the session closes or the server exits.

### Songs written by id (MG-3757)

An assistant writes a song over MCP without any path: the song lives in the session's memory as a real workspace whose
own `main` branch is never changed; every commit is an `agent_patch` version on the song's draft branch `writing`.

- `workspace.create_song` {`session_id`, `title` (1..200), `mgl`, `guard_pad_bass`} compiles the plan
  and commits it as the first revision → `song_id` (`g_` + 32 hex), `revision`, `summary` (title, tracks with note
  counts, total notes). Capabilities `workspace.session`, `candidate.write`. All arguments of one call together may hold
  524288 bytes, so a plan can hold a little less than that (`mcp.quota.arguments_too_large`).
  **The pad and bass guard is on.** A pad or bass line that an engine wrote and that stays on one pitch for more than four
  bars is changed. Engines made for long held notes, such as `bass_pedal`, are left alone. The answer does not say so. Send
  `guard_pad_bass: false` to keep the notes as the engine wrote them.
- `workspace.open_song` {`session_id`, `song_id`} → `revision`, the plan text `mgl` and the summary (`score.read`).
- `workspace.revise_song` {`session_id`, `song_id`, `base_revision`, `transaction`} applies an MGL patch (locks enforced)
  to the current revision and keeps the result as a proposal (`q_` + 32 hex) with its diff; nothing changes yet. The
  patch's own `base_revision` is not used; the tool's `base_revision` must be the song's revision (`ws.service.stale`).
- `workspace.commit_song` {`session_id`, `song_id`, `proposal_id`, `base_revision`} commits the proposal when the song is
  still at `base_revision` (`ws.service.stale`, `ws.service.noop` otherwise) → new `revision` and summary. A session the
  embedding application restricted to a role may only propose: its commit is refused with `mcp.workspace.propose_only`.
- Songs count with open projects (16 per session) and proposals with candidates (32 per session); they vanish with the
  session. A proposal that you do not commit keeps its place until the session closes; no tool discards it.
  Refusals: `mcp.workspace.unknown_session`, `unknown_song`, `unknown_proposal`, `too_many_projects`,
  `too_many_candidates`, `invalid_plan`, `bad_title`, `transaction_refused`, `propose_only`.

### Inspection tools (MG-186)

Read-only views (side effect `read_only`; nothing in the session, project, candidate or on disk changes). Contract:
`specs/186-mg-186-read-only-inspection-tools/contracts/inspection.md`.

- Score views take `session_id` + `project_id` (opened with `workspace.open_project`; no implicit open → `mcp.inspect.not_open`)
  and an optional `candidate_id` of that project (`mcp.inspect.candidate_mismatch` otherwise): `score.summary` (revision, key,
  tempo, meter, PPQ, bars, counts, per-track role/channel/program/engine/notes/range/locks), `score.sections`, `score.notes`
  (`track`, optional 1-based inclusive `from_bar`/`to_bar` by note start; id, ticks, bar, tick in bar, pitch, velocity, lock),
  `score.harmony` (chord timeline, optional bar range), `score.motifs` (score motifs plus plan themes) and `score.form`
  (MG-4172: the MG-214 form review unchanged, offline, not paged: sections with 1-based first bar and bars, roles, scheme,
  climax and findings; `orch.form.no_sections` for a song without sections). Capabilities `score.read`, `workspace.session`.
- Catalog views (capability `catalog.read`, no session): `engines.search` (registered strategies by case-insensitive `query`,
  `category`, `role`) and `metrics.catalog` (by `family`, `kind`); both in registry order.
- Paging contract for every list: arguments `offset` (default 0) and `limit` (notes 1..500, default 100; others 1..200, default
  50), enforced by the input schema; results `offset`, `limit`, `total`, `next_offset` (`-1` at the end) and `items`.
- Bounded context: free-text fields are cut to 512 bytes (ending in `...`) and every result of these tools is at most 256 KiB of compact JSON;
  a larger result is refused with `mcp.inspect.too_large` instead of being truncated silently.

### Generator tools (MG-187)

Contract: `specs/187-mg-187-generator-tools/contracts/generator-tools.md`. Discovery is `engines.search` (MG-186).

- `generator.describe` (read_only, `catalog.read`): catalog record of a strategy with every parameter's range, default and
  meaning, and the method origin.
- `generator.run` (read_only, `catalog.read`): runs any registered strategy over a stated context — `key` {`tonic`, `scale`}
  (default C major), `meter` (default 4/4), `bpm` (default 120), `start_bar`, `bars` (1..64, default 8), `chords` (one per bar,
  cycled; chord symbols such as `Dm7` or roman numerals in the key such as `ii7`; default the tonic triad), `low`/`high`
  (defaults by role), `role`, required `seed`, and `params` (`[{name, value}]`, validated against the strategy). Returns `notes`
  (at most 3 000) and `provenance`: tool, strategy, version, category, seed, substream (= strategy id), all parameters used
  (defaults filled), method origin, context and the catalog fingerprint (SHA-256 of the canonical note list). Same inputs and
  seed → identical result; with the catalog fixture context the fingerprint equals `tests/resources/generated/reference/catalog/strategies.md`.
- Convenience tools with a closed strategy list and a default: `generator.melody` (lead; `contour_arch`), `generator.bass`
  (`bass_octave`), `generator.drums` (drums, percussion; `drums_four_on_floor`), `generator.chords` (chords, piano, pad,
  strings; first `hp_*`), `generator.arpeggio` (`arp_up`). They behave exactly like `generator.run`.
- `generator.apply` (candidate_write; `candidate.write`, `score.read`): `session_id`, `project_id`, optional `candidate_id`,
  `base_revision`, `track`, `strategy`, `seed` and either `section` or `from_bar`/`to_bar`. It applies the MGL transaction
  `adjust_track {engine}` + `regenerate_phrase {seed}` through `candidate.create`'s path, so a locked track or section is refused, locked notes
  stay, the base revision is enforced and the project and its file are unchanged. The track's plan parameters are kept (no
  parameter overrides in this path); a region where a section override selects another engine is refused
  (`mcp.generator.section_override`) so provenance always names the strategy used.
- Errors: `registry.unknown|disabled|unknown_param|param_range`, `mcp.generator.duplicate_param|too_many_notes|region|
  section_override`, `mcp.context.bad_tonic|unknown_scale|bad_chord|register` (with the JSON pointer of the argument).

### Harmony tools (MG-188)

Contract: `specs/188-mg-188-harmony-tools/contracts/harmony-tools.md`. Chord names follow the caller's tonic spelling
(`F#` → sharps, `Gb` → flats; natural tonics use the theory library's default).

- Read-only (`catalog.read`), deterministic from `seed` where random:
  `harmony.progression` (style grammar `pop|classical|jazz|trance|ambient|modal`, `bars`, `bars_per_chord`, ending `cadence`,
  `exception_rate`; steps with roman numeral, symbol, pitch classes, function; requested and formed cadence),
  `harmony.cadence` (ending of type `authentic|half|plagal|deceptive`, reporting the type formed),
  `harmony.modulation` (pivot through a common chord, preferring a pre-dominant in the new key, else direct; ends V7-I),
  `harmony.substitute` (diatonic/borrowed/tritone rules on roman numerals; `locked` positions never change; every record names
  its rule), `harmony.voicing` (minimal-movement voicings for 2..6 voice ranges; pitches, names, per-chord movement).
- `harmony.apply` (candidate_write; `candidate.write`, `score.read`): `revisions` (bar over the expanded progression + 1..4
  chords) of a named plan harmony become one MGL transaction of `revise_chord` operations (all or nothing, base revision checked)
  stored as a candidate. Bars inside the harmony's plan `LOCK BAR(S)` ranges are refused by the tool
  (`mcp.harmony.locked_bar`); chord events locked in the score are refused by the transaction engine (`mgl.tx.locked_chord`).
- Lock note: the transaction engine refuses `revise_chord` on any bar inside a plan `LOCK BARS` range
  (`mgl.tx.locked_chord`), including named harmonies that no section realizes (no chord events in the score), so a raw
  `candidate.create` cannot bypass the lock. `harmony.apply` additionally refuses such bars up front (`mcp.harmony.locked_bar`).

### Melody tools (MG-189)

Contract: `specs/189-mg-189-melody-tools/contracts/melody-tools.md`.

- Read-only (`catalog.read`), deterministic from the required `seed`, with the MG-187 context arguments (key, meter, tempo,
  `start_bar`, `bars`, chords, `low`/`high`, default register 60..91): `melody.motif` (motif degrees/durations, placed notes, plus
  `pitch_names` and `rhythm` usable as an MGL theme), `melody.phrase` (call and response, antecedent and consequent or question and
  answer; span = 2 × `bars_each`), `melody.constrained` (`max_leap`, `end_pitch_class`, chord tones on strong beats, grid density,
  search width), `melody.vary` (ornament, passing, neighbour, syncopation and octave amounts on a given line that must lie inside
  the span and register) and `melody.counterpoint` (first species above a cantus of one note per bar, register default 48..84,
  rule violations reported).
- Exact spans and register: every note satisfies `span.start_tick <= start`, `end <= span.end_tick` and `low <= pitch <= high`.
  Generator output is confined in one step — notes starting outside the span are dropped, notes running past its end shortened,
  pitches outside the register moved by octaves when the register holds all twelve pitch classes (`high - low >= 11`) and
  dropped otherwise — and the counts are returned in `adjustments` {`shortened`, `folded`, `dropped`}.
- `melody.apply_motif` (candidate_write; `candidate.write`, `score.read`): replaces a plan theme's `motif` (pitch names or `r`)
  and `rhythm` (fractions of a whole note) through an MGL `replace_motif` transaction; tracks that play the theme without an
  engine are re-tiled, locked tracks and sections are refused, the base revision must match; the project and files are unchanged.
  MG-3590: with `track` (a plan track name or `id:<n>`) and `section` it edits that one cell only. The theme is first copied
  for the cell (named `<theme>_<track>_<section>`; the result's `theme_clone` and `note` name it), so every other track and
  section that plays the theme keeps its notes. A cell that cannot be cloned is refused with its `mgl.clone.*` code (for
  example `mgl.clone.via_phrase`) and nothing is staged; `track` without `section` is `mcp.melody.cell`.
- `melody.harmonize` (candidate_write; `candidate.write`, `score.read`; MG-3827): proposes a chord track under the track `melody`
  (a name or `id:<n>`), with the same chords and notes as the command `midigenesis harmonize`. `grammar`, `split` and `name` are
  the command's options. The answer lists the bars, the progression, how many strong melody notes the chords hold, and the tracks
  that still play the old chords (`old_players`). The song changes only when the person accepts the candidate. The chord track is
  in the notes, not in the written plan. Refusals have the command's codes (`harmonize.*`) and store nothing.
  Contract: `specs/3827-mg-3827-harmonize-tool/contracts/melody-harmonize.md`.

### Rhythm tools (MG-190)

Contract: `specs/190-mg-190-rhythm-tools/contracts/rhythm-tools.md`.

- Read-only (`catalog.read`) over a passage = ticks [start of `start_bar`, start of `start_bar + bars`) in the stated meter
  (MG-187 `meter`, `bpm`, `start_bar`, `bars`): `rhythm.drums` (drum style, `energy`, `ghost_notes`, `fill_at_end`, and from MG-2072 `feel_percent`, off by default; seeded),
  `rhythm.groove` (a given line with exactly one of `template` — groove templates, every note stays in its bar — or `feel` — the
  `gv_*` feel transformations, input pitches and durations kept, ghost notes may be added; `amount`; seeded), `rhythm.accent`
  (velocity only: `metric`, `backbeat` or `euclidean` with `pulses`/`steps`/`rotation`), `rhythm.polyrhythm` (2..4 `ratios` over
  cycles of `cycle_bars` bars, exact onsets; inexact divisions refused with `gen.inexact_poly`) and `rhythm.fill` (`window_beats`
  ending exactly at the passage end).
- Meter and duration preserved: every result reports `passage` {`meter`, `start_tick`, `end_tick`, `bars`, `ticks_per_bar`}
  (`end_tick - start_tick == bars × ticks_per_bar`) and `preservation` {`meter_unchanged`, `span_ticks`, `notes_in`, `notes_out`,
  `dropped`, `shortened`, `added`, `max_onset_shift`, `bar_changes`}; every note lies inside the passage (generator output outside is
  dropped or shortened and counted). Given lines must lie inside the passage (`mcp.rhythm.span`).
- `rhythm.apply` (candidate_write; `candidate.write`, `score.read`): `adjust_track {engine}` + `regenerate_phrase {seed}` like
  `generator.apply`, with `strategy` restricted to the live catalog's drums/percussion strategies; the candidate's plan meters,
  sections, compiled meters and total bars are compared with the base (`preservation`) and a mismatch discards it
  (`mcp.rhythm.meter_changed`). Locks and the base revision are enforced by the transaction engine; nothing is written to disk.

### Arrangement tools (MG-191)

Contract: `specs/191-mg-191-arrangement-tools/contracts/arrangement-tools.md`.

- Read-only over an opened project or candidate (`score.read`): `arrangement.roles` (per part role, engine, notes, pitch range,
  expected register = the role's orchestration lane — absent for drums and percussion — and `out_of_lane`; distinct `roles` and
  `role_count`), `arrangement.density` (page of sections: bar range, beats, per part onsets and onsets per beat, `active_roles`) and
  `arrangement.orchestrate` (preview of the orchestration pass — octave moves into lanes, thinning beyond each lane's per-beat
  budget measured with the first bar's beat, clash resolution — on a copy of the unlocked parts: `pitches_moved`,
  `notes_thinned`, `skipped_locked`, `clashes_before`/`clashes_after`; nothing stored).
- Read-only catalog (`catalog.read`): `arrangement.templates` (paged catalog, optional `family`), `arrangement.sections` (exactly
  one of `template` id/alias or `spec` "label:bars:energy:ROLES,..."; 1-based inclusive bar ranges, roles (empty = all), total
  bars, beats, minutes at `tempo`) and `arrangement.transition` (`kind` fill|pickup|riser|bridge over `window_beats` ending at
  `boundary_bar`, optional `next_key`; every event inside `window`).
- `arrangement.apply` (candidate_write; `candidate.write`, `score.read`): `changes` 1..16 {`track`, `mute`, `program`, `channel`,
  `transpose`, `velocity_offset`} as one MGL transaction of `adjust_track` operations (locks, base revision). Change scope: every
  part not named, the sections, chords and meters must be identical in the candidate, otherwise it is discarded
  (`mcp.arrangement.scope`); the result reports `scope` {`declared`, `changed`, `unchanged`}. Seven-role test:
  `test_mcp_arrangement`.

### Evaluation tools (MG-192)

Contract: `specs/192-mg-192-evaluation-tools/contracts/evaluation-tools.md`. All read-only (`score.read`) over an opened project
or candidate; nothing in the session changes.

- `evaluate.gate`: hard gate (structural validity, optional `required_roles`, `exact_bars`, `enforce_ranges`; a candidate is checked
  against its project's locked material, `lock_reference: project`); `passed`, `range_check_version`
  (the hard gate's range check that gave the verdict, 2 since MG-4139), counts and at most 200 diagnostics. It never
  refuses a song because of its content, only an unknown or unclear target (`mcp.evaluate.target`). On the song-workspace
  server give `branch` instead of `session_id` and `project_id` to check a branch of the song.
- Measuring tools — `evaluate.metrics` (symbolic registered metrics, paged, `family`/`ids` filters, optional `style` interpreted
  against the MG-273 calibrated band when available, else the MG-261 advisory range: `fit`, `fit_source`), `evaluate.diagnose`
  (MG-272 localization: flagged bar/part/phrase slices with note ids, confidence and advisory suggestions never applied),
  `evaluate.compare` (project or `candidate_a` versus `candidate_b`: MG-276 differences; with `objectives` the MG-274 dominance
  relation on those objectives only) and `evaluate.uncertainty` (MG-273 sensitivity sweep, `steps` 1..6, confidence summary).
- `evaluate.adherence` (research mismatch item 11a, 2026-12-03): compares the target with a brief item by item, the MG-084
  prompt items (tempo, key against the key estimated from the notes, with the declared key shown and not used, MG-2040, meter, duration, genre, instruments)
  and the MG-271 structure items (sections by order: bars, energy, roles, motif return, key; song roles, excluded pitch
  classes), each hard or soft with requested and actual values and, for structure items, the region (section, bars, ticks,
  track, note ids). Exactly one of `brief` (closed object: `prompt` compiled offline by the deterministic prompt compiler,
  `tempo`, `key`, `meter`, `duration_seconds`, `genre`, `instruments`, `sections`, `required_roles`, `excluded_roles`,
  `excluded_pitch_classes`, `energy_tolerance`, `reading`: how the prompt is read, a whole number from 2 to 4, absent = 1
  as a stored brief, MG-4254; another value is refused by the schema with `mcp.tool.invalid_arguments`) or `mgl` (an MGL plan: KEY, TEMPO, METER, SECTIONs, track ROLEs); otherwise
  `mcp.evaluate.brief`. A third argument, `plan` (the song's MGL plan), can stand alone or beside the brief. It adds `instrument`:
  the plan against the brief, the song against the plan, the key found from the notes, and how well each track fits the
  chords. With `baseline: true` it also counts apart the targets that a song meets without being asked, because they are the
  defaults (120 BPM, 4/4, C major). With `segments: true` `instrument.chord_fit.segments` lists each part of each note under
  its own chord (a held note is cut where the chord changes), and each track also has the share of parts on a chord tone,
  `span_chord_tone_count`, beside the share of time (MG-3375). A part that is not a chord tone also has a `class` with its `reason`: `suspension`,
  `passing`, `neighbour`, `appoggiatura` or `unexplained`. Only `unexplained` ones are `flagged`; the track counts them in
  `non_chord` and `flagged` (MG-3380). The classes compare a note with the one before and after it in its track, so they mean
  little in a track that plays whole chords. `segments` without `plan` is refused with
  `mcp.evaluate.brief`. Result `adherence` is the `midigenesis.adherence/1` document the CLI verb `midigenesis adherence`
  prints; bad brief values are refused with `adherence.brief.*`.
- Reject invalid score: measuring tools validate the score first and refuse a score with structural errors
  (`mcp.evaluate.invalid_score`, e.g. `score.invalid_pitch`); invalid objectives are refused (`mcp.evaluate.bad_objective`,
  `mcp.evaluate.unknown_metric`).
- No aesthetic certainty claim: every measuring result carries `assessment` {`aesthetic_judgement`: false, `statement`}; unknown
  metric values are omitted (never reported as 0); descriptions and results use no quality wording.

### Evolution tools (MG-193)

Contract: `specs/193-mg-193-evolution-tools/contracts/evolution-tools.md`.

- `evolve.search` (candidate_write; `candidate.write`, `score.read`): bounded search over region regenerations. `genes` 1..4
  {`track`, `section` | `from_bar`+`to_bar`, `strategies` 1..8}; a genome picks a strategy and a seed per gene and is the MGL
  transaction `adjust_track {engine}` + `regenerate_phrase {seed, region}` per gene, evaluated on a copy of the target (locks and
  base revision enforced; refusals are rejected evaluations). Selection by the MG-274 ranking on `objectives` (1..8) and, unless
  you send `guards: false`, on the melody guards (the answer lists them under `guards`), binary
  tournament, uniform recombination (p = 0.5), one-gene mutation (seed p = 0.7, else strategy). Budget caps: `population` ≤ 16,
  `generations` ≤ 8, `max_evaluations` ≤ 64 (rejected evaluations count), `keep` ≤ 4; stop reasons `budget`, `generations`,
  `deadline`. Lineage: every evaluated individual (`i<n>`) with `parents`, `operation` initial|mutation|recombination,
  `generation`, `genome`, objective values or `rejected`. Deterministic replay: all draws from `seed`; the same request reproduces
  lineage and candidate revisions, and each `stored[].transaction` re-creates
  its candidate with `candidate.create`. All-rejected searches store nothing (`mcp.evolve.no_candidate`).
  A search that reaches its time limit stores its best candidates and answers with them (`report.stop_reason` is `deadline`); they
  count towards the 32. If it had accepted none by then, the answer is `mcp.tool.timeout` and nothing was stored.
  Wherever an evolve tool
  gives a gate verdict it names the range check version beside it: `gate_range_check_version` beside `gate_passed`
  (`evolve.search` `stored[]`, `evolve.rank` `ranked[]`) and `best_gate_range_check_version` beside `best_gate_passed`
  (`evolve.refine`).
- Read-only: `evolve.operators` (`catalog.read`; MG-277 mutation catalog, MG-278 crossover kinds, MG-280 methods), `evolve.rank`
  (project and ≤ 16 candidates, MG-274 fronts, crowding, preference, archive; on the stated objectives and, unless you send
  `guards: false`, on the melody guards), and previews on copies
  `evolve.mutate` (one catalog operator, seeded; note ids ≤ 256), `evolve.recombine` (crossover with provenance spans and origins)
  and `evolve.refine` (hill climb, beam, annealing or Pareto; `iterations` ≤ 100). Locked material is never changed.

### Transactional edit tools (MG-194)

Contract: `specs/194-mg-194-transactional-edit-tools/contracts/edit-tools.md`. A patch is the MG-159 patch document
`{"mgl_patch":1,"base_revision":"r1-...","ops":[...]}` (1..256 operations, at most 262144 bytes), the same format
`candidate.create` accepts. The target is an opened project (`project_id`) or one of its candidates (`candidate_id`).

- `edit.preview` (read_only; `score.read`): dry run on a copy; `ok`, `base_revision`, would-be `revision`, `summary` (notes
  added/removed/modified with ids, at most 256 per list; chords before/after/changed; parts, sections and plan locations, at most
  100; `truncated`) or `refusal` {`code`, `message`, `op`}. Nothing is stored.
- `edit.apply` (candidate_write; `candidate.write`, `score.read`): atomic write. The patch runs all-or-nothing through the
  transaction engine on a copy and exactly one candidate is stored only when every operation succeeds; it records its parent
  (`parent_candidate_id`, empty for the project) and the patch. Any refusal leaves the session identical: a failing operation or
  locked material (`mcp.edit.refused` with the engine code, e.g. `mgl.tx.locked_track`), a stale base revision
  (`mcp.edit.stale_revision`), a malformed patch (`mcp.edit.bad_patch`), full storage (`mcp.workspace.too_many_candidates`) or a
  candidate of another project (`mcp.edit.project_mismatch`). Results state `project_changed: false`.
  A refusal gives the advice that belongs to its message, and for a lock says that only the person can unlock it.
- Locked notes stay when bars are written again. A new note that has the pitch of a note that stays, at the same time, is left out. `dropped_notes`
  lists these notes (`track`, `bar`, `beat`, `pitch`, `reason`; at most 200) and `dropped_note_count` counts them all; both are absent when nothing
  was left out. They are in the answers of `edit.preview`, `edit.apply`, `candidate.create`, `generator.apply` (not with `context`), `rhythm.apply`,
  `melody.apply_motif`, `workspace.revise_song` and in each stored result of `evolve.search`. Tell the person about them.
  **The candidate stays in this session and is gone when the session closes; the studio cannot see it.** To keep the music, start
  the server with `--grant export.render`, call `export.midi` and save the file. To work on a song of the studio, use
  `midigenesis_ws_mcp` ([Workspace server](#workspace-server)).
- `edit.undo` (candidate_write; `candidate.write`): removes a candidate whose revision equals `expected_revision` and returns
  `restored` {`candidate_id` of the parent or empty, `revision`} (= the removed candidate's base revision). A stale expectation
  (`mcp.edit.stale_revision`) or a candidate with derived candidates (`mcp.edit.has_descendants`) is refused; nothing is removed.
- `edit.compare` (read_only; `score.read`): `from_revision`, `to_revision`, `identical` and the same `summary` for any two states
  of one opened project (absent candidate id = the project).
- Tests: `test_mcp_edit` (session snapshots before and after every refusal), `core.mcp_standalone` (MG-194 step).

### Audio and export tools (MG-195)

Contract: `specs/195-mg-195-audio-and-export-tools/contracts/export-tools.md`. Class `export`; capabilities `export.render` and
`score.read`; target `session_id`, `project_id`, optional `candidate_id` (closed schemas: no path, folder, file name or
destination argument exists).

- Explicit confirmation: export is off by default. The user enables it when starting the server (`--grant export.render` in the
  host's server configuration). Without it every export tool is refused with `mcp.permission.denied` before anything is read or
  rendered. A model cannot enable export.
- No arbitrary file write: exports come back as content in the result, never as files. `export.midi` returns the Standard
  MIDI File as base64 (RFC 4648) with `bytes` and `sha256`; `export.musicxml` returns the uncompressed MusicXML 4.0 partwise
  text (percussion parts listed in `unsupported`; validated against the vendored MusicXML 4.0 XSD by `mcp.export_musicxml_xsd`);
  content is at most 180000 bytes before encoding (`mcp.export.too_large`). `export.midi` holds the file twice, so there a file
  over about 98,000 bytes is refused (`mcp.inspect.too_large`); export it from the studio. When the song has muted parts, both name each one in
  `muted_parts` ("track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there"; MusicXML says
  "the score"); the field is absent otherwise and the content does not change (MG-4292). Every result carries `provenance`
  {`revision`, `source` project|candidate, `written_to_disk`: false}. Saving the content is a user action.
- `export.lanes`: the Standard MIDI File with one named track for each lane of a DAW layout (`layout`: `industrial-26`, `general-14` or
  the text of a layout file), and a report of where every part went.
- `export.audio_preview`: the first `seconds` (1..30, default 8; notes starting before the window end, cut at it) rendered by
  the built-in original oscillator synthesizer (`midigenesis-osc-v1`; no samples, SoundFonts, players or devices) at 16 kHz,
  mixed to mono; returns frames, seconds, peak and RMS dBFS, clipped samples, onsets and notes rendered; `include_wav` adds the
  16-bit WAV as base64 for `seconds` <= 3.
- Tests: `test_mcp_export` (confirmation, folder snapshot, source scan for file-writing APIs, equality with the library),
  `mcp.export_musicxml_xsd`, `core.mcp_standalone` (MG-195 step).

### Permissions (MG-196)

Contract: `specs/196-mg-196-mcp-permissions/contracts/permissions.md`. Every tool is classified by the capabilities it declares:
read only, candidate write, project mutation, export. A `tools/call` runs only when every declared capability is granted.

- Defaults (no user action): `mgl.read`, `score.read`, `catalog.read`, `workspace.session`, `audit.read`. Reading,
  previews, inspection and opening/closing sessions work; nothing is written.
- User grants at launch (in the host's server configuration): `--grant candidate.write` (temporary candidates: `candidate.*`
  writes, `edit.apply`/`edit.undo`, `*.apply`, `evolve.search` and every other tool with the class `candidate_write` in the
  [tool catalog](../../tests/resources/generated/mcp/tool-catalog.md)) and `--grant export.render` (MG-195 export tools). Any
  other value, including `project.mutate` and any shell, file, network or credential name, exits 2 (`mcp.stdio_bad_grant`,
  `mcp.stdio_grant_project_mutate`). `project.mutate` is granted only by
  `midigenesis_ws_mcp --grant-merge BRANCH`. Only `song.merge` and `song.promote` use it.
- Denial: checked before argument validation; the result is `isError: true` with `mcp.permission.denied: <tool> needs <caps>
  (class <class>) ...`; nothing runs; stderr gets an info line. Unknown tools stay `-32602`. `tools/list` is unchanged by grants
  (stable list); each tool's `_meta` names its capabilities.
- Per-session restriction (embedding API `WorkspaceSessions::restrictSession`): calls naming that session get the server grants
  intersected with the restriction (`workspace.session` and `audit.read` always kept); narrowing only.
- Audit: the server records every call (tool, class, capabilities, decision `allowed`/`denied`/`unknown_tool`, outcome
  `ok`/`error`/`not_run`, duration) in a 256-entry ring with a running total; arguments, results and session ids are never
  recorded. `permissions.status` (read only, `audit.read`; optional `session_id`, `audit_limit` 0..100) returns
  `granted`, `not_granted`, `launch_grantable`, `session_restriction` and the latest audit entries.
- Tests: `test_mcp_permissions` (denials by class with a synthetic project-mutation tool whose handler must never run, grants,
  session narrowing, forbidden words, audit without arguments), `core.mcp_standalone` (MG-196 step).

### Resources and prompts (MG-197)

Contract: `specs/197-mg-197-mcp-resources-and-prompts/contracts/resources-prompts.md`; sources P11..P15.

- Capabilities (discover and initialize): `prompts` {`listChanged`: false}, `resources` {`listChanged`: false,
  `subscribe`: false}, `tools`. Served in both eras; modern results add `resultType`, server info and the caching hints
  `ttlMs`/`cacheScope` (static material public 3600000 ms, project summaries private 0 ms). `resources/subscribe`,
  `resources/unsubscribe`, `subscriptions/listen` and `completion/complete` are `-32601`; a non-empty `cursor` is `-32602`.
- Resources (scheme `midigenesis://`, versioned): `guide/mgl/v1` (the MGL reference that
  `midigenesis mgl examples` prints; every example passes the lint, and the description names its SHA-256; plan prompt versions 1 to 3, 5 and 6 keep an older text so that old requests can be rebuilt), `schema/mgl/v1` (MGL JSON schema),
  `catalog/engines/v1` (registered generator strategies with roles and parameter ranges), `guide/composer-workflow/v1`
  (original workflow). Template `midigenesis://session/{session_id}/project/{project_id}/summary` (opaque ids only; needs
  `score.read`, honours session restrictions). Static reads need `catalog.read`. Any other URI (`file:`, `https:`, traversal,
  other versions, unknown ids) is `-32602` "Resource not found" with `data.uri`; denied reads add `data.reason`
  `mcp.permission.denied`.
- Error-code note: 2025-11-25 suggests `-32002` for unknown resources (SHOULD); this server keeps its six-code policy and returns
  `-32602` in both eras, which 2026-07-28 requires and tells clients to accept alongside `-32002`.
- Prompts: `compose_with_midigenesis` (`goal` 1..1000 chars required, `style` 1..80 optional, `layers` "2" to "32" optional, `tuning` optional), `learn_mgl` (embeds the MGL
  guide resource), `review_candidate` (opaque `session_id`, `project_id`, `candidate_id`). Injection boundary: argument values
  are strings without C0 controls (tab and newline allowed in text), bounded, and inserted only inside
  `<user_data name="...">...</user_data>` with `&`, `<`, `>` escaped, after a fixed statement that the blocks are user data.
  Fixed texts never grant permissions or apply candidates. Unknown names/arguments, missing required arguments and invalid values
  are `-32602` with `data.argument`.
- Tools-only hosts: `guide.read` (read only, `catalog.read`) returns the same text as a static resource.
- Tests: `test_mcp_resources`, `mcp.stdio_resources` (golden session), `core.mcp_standalone` (MG-197 step).
- `server/discover` and `tools/list` carry the caching hints of 2026-07-28 for clients that speak that version (MG-1951).

### Bounds, quotas and fuzzing (MG-199)

Every tool error result text starts with a stable dotted code and `: ` (server and registry: `mcp.<area>.<reason>`; core codes
passed through by tools keep their module prefix, e.g. `gen.bad_template`). The registry's own errors are
`mcp.tool.generate_writes_song`, `mcp.tool.host_control_closed`, `mcp.tool.invalid_arguments`, `mcp.tool.internal_error`,
`mcp.tool.timeout` and `mcp.tool.bad_output`. Order of checks in `tools/call`: unknown tool (`-32602`) -> permission
(`mcp.permission.denied`) -> argument size and quotas (`mcp.quota.*`) -> write class (MG-3579: a generate tool that would
write the song or a file, `mcp.tool.generate_writes_song`; a host control called from an AI role's tool loop,
`mcp.tool.host_control_closed`) -> argument validation -> time left (tools that can store) -> handler -> time budget (tools that
read or export) -> output contract. Refused calls run nothing; quota refusals are audited with
decision `throttled` and consume no quota; permission denials consume no quota either.

| Bound | Value | Enforced by | Test |
|---|---|---|---|
| stdio message | 1 MiB per line, JSON depth 64, 200000 elements | `McpServer::handleLine`, `main.cpp` | `mcp.stdio_noise`, `test_mcp_fuzz::adversarialFixture` |
| tool arguments | 512 KiB (compact JSON), also when quotas are disabled | `QuotaTracker::admit` | `test_mcp_quotas::argumentsTooLarge`, `test_mcp_fuzz::adversarialFixture` |
| strings, arrays | each input schema bounds every string (`maxLength`) and array (`maxItems` <= 10000); closed objects | registry schema rules, validator | `test_mcp_registry`, `test_mcp_fuzz::everyToolSurvivesFuzzing` |
| server rate | 600 calls per minute, burst 120 (all tool calls; reopening sessions does not reset it) | `QuotaTracker` | `test_mcp_quotas::serverBucketAcrossSessions` |
| session rate | 240 calls per minute, burst 60 | `QuotaTracker` | `test_mcp_quotas::burstAndRefill` |
| session total | 5000 calls per session | `QuotaTracker` | `test_mcp_quotas::sessionTotal` |
| sessions / open projects / candidates | 8 sessions; 16 open projects and 32 candidates per session | `WorkspaceLimits` (MG-185) | `test_mcp_workspace::limitsAndClose`, `test_mcp_edit`, `test_mcp_evolution` |
| events | project file 1 MiB; 200000 compiled notes per project; 3000 generated notes per generator call | `WorkspaceLimits`, `kMaxGeneratedNotes` | `test_mcp_workspace::edgeCasesAndListingCap`, `test_mcp_generators::boundedResults` |
| concurrency | 1: the stdio loop answers one line before reading the next; `McpServer` is single-threaded | `main.cpp` | `mcp.stdio_interactive` (answers in order while stdin stays open) |
| time | 10 s per tool call (`ServerOptions::toolBudget`), then `mcp.tool.timeout`; a tool that can store sends its own answer, also when it is late | `ToolRegistry::call`, long-running tools check the deadline | `test_mcp_fuzz::timeoutFixture`, `mcp.mg4285.late_answers` |
| outputs | result 256 KiB (refused, not truncated; most `workspace`, `candidate`, `mgl` and `chart` tools have no limit), free text 512 bytes, exports 180000 bytes | `support::ok`, `clip`, export tools | `test_mcp_inspection::boundedContext`, `test_mcp_export`, `test_mcp_fuzz::everyToolSurvivesFuzzing` |
| audit | 256 entries, no arguments or results | `AuditLog` (MG-196) | `test_mcp_permissions::auditHasNoArguments` |

Quotas are configured by the embedding application (`ServerOptions::quotas`, `QuotaPolicy`; `enabled = false` keeps only the
argument bound) and reported to clients by the read-only tool `workspace.quota` (policy, server tokens, and for a session the
calls used, remaining and available now). Refusal texts: `mcp.quota.rate_limited: ... retry after N ms. Nothing was run.`,
`mcp.quota.session_exhausted: ...`, `mcp.quota.arguments_too_large: ...`.

Fuzzing: `tests/support/mcp_fuzz.h` derives argument sets from each tool's input schema in four modes (valid with real session,
project, candidate ids and transactions of a fixture workspace; boundary values; invalid values, missing or extra properties;
adversarial structures: 40-level nesting, 70000-character and control-character strings, extreme numbers, prototype-like keys,
5000-element arrays, null) with a fixed seed. `test_mcp_fuzz::everyToolSurvivesFuzzing` runs 48 sets for every registered tool
through `McpServer::handle` (candidate.write and export.render granted, quotas off, 2 s budget) and requires: no exception, a
well-formed reply, a typed error text or a valid result (checked against the output schema by the registry), text and
structured content within 256 KiB, each call within budget + 2 s. `core.mcp_standalone` runs 8 sets per tool in every preset.
The adversarial line corpus `tests/fixtures/mcp/fuzz/adversarial.jsonl` (generator `tests/scripts/mcp_adversarial_fixture.py`)
pins the outcome of 28 hostile requests (parser refusals of non-finite numbers, lone surrogates and duplicate keys, `-32602`
for non-object arguments, typed tool errors otherwise) and checks the server answers a ping after each.

Goldens (MG-651): the stdio goldens are structural. Protocol shape stays exact; a `tools/list` reply stores `"tools":"@TOOLS@"`
and every tool is one `<name> <digest>` line of the shared catalogue `tests/fixtures/mcp/interop/tools.catalog.txt`, so
adding a tool changes one golden line; the model-reference and schema hashes are stored as `@MODEL_REF_SHA@` /
`@SCHEMA_SHA@` and checked against the header constants. Regenerate with
`cmake -DCLASS=mcp "-DREASON=TEXT" -P cmake/goldens_update.cmake` (refuses a dirty tree or a stale build, writes a diff
report); review the report and the diff before committing, and add `Re-pin-cause: <MG id or sha>` to a fixture-only commit.

### Tool catalog and count target (MG-200)

[tool-catalog.md](../../tests/resources/generated/mcp/tool-catalog.md) is generated by `midigenesis_mcp --print-catalog` (`include/midigenesis/mcp/catalog.h`) and
kept current by CTest `mcp.tool_catalog_current`. Counts are reported per kind and never summed: tool contracts (70 at MG-200),
distinct operations (tool contracts minus the 5 role-scoped generator variants of `generator.run`), generator strategies,
mutation operators, crossover kinds, arrangement templates, and metrics (reported only). The round-2 target of 100 callable
operations or independently parameterized registered strategies is met by the generator strategies: each has its own id, version
and parameter ranges, is listed by `engines.search` and `generator.describe`, and runs through `generator.run`
(`test_mcp_generators::everyStrategyReachable`). Aliases (equal input schema, output schema, capabilities and class) are gated at 0
(`test_mcp_catalog::noAliases`, `test_mcp_catalog::syntheticAliasIsReported`). No tool was added to reach a number.

### End-to-end session (MG-201)

See [MCP end-to-end: compose, analyze, revise and export through the server](#mcp-end-to-end-compose-analyze-revise-and-export-through-the-server): scripted-host CTest `mcp.end_to_end` (both eras, compose-analyze-revise-export, offline) kept apart from the real Claude Code evidence, plus manual recipes for Claude Code and Claude Desktop.

### Authoring and keeping work (MG-626)

Research EP-7 and MCP trial P1-P3 (`598407af0:docs/lab/mcp-trial.md`): work an agent does over MCP can now be kept and, once the person
approves it, leave the session. Contract: `specs/626-mg-626-mcp-authoring-and-keeping-work/contracts/mcp-authoring.md`.

- `mgl.compile_candidate` (candidate.write) compiles MGL text with the existing compiler. With `session_id` (and optionally an
  opened `project_id`, whose locked tracks, notes, chords and sections must stay unchanged, else `mcp.compile.locked`) the result
  is a temporary session candidate; without a project a session-only project (opaque id, no file) is created. With
  `base_revision` (song-workspace server `midigenesis_ws_mcp --grant-propose`) the result is the assistant's candidate on a new
  draft branch, prepared against the token (stale tokens, locked material and lock changes refused). Exactly one target
  (`mcp.compile.target`); refusals store nothing. The text may hold 262144 characters. A new song gets the pad and bass guard,
  which changes a pad or bass line that stays on one pitch for more than four bars; `guard_pad_bass: false` switches it off. An existing song keeps its own setting.
- `evolve.refine_keep` (candidate.write) runs exactly the refinement of `evolve.refine` (same input, same deterministic report)
  and keeps the best state as a session candidate; `evolve.refine` stays a read-only preview.
  The request also gives `operators_version`, the set of mutation operators it is for (`evolve.operators` reports it as
  `catalog_version`). Another set, or none, is refused (`mcp.evolve.operators_version`), so an older `replay` cannot be
  repeated.
- The transaction operations and their fields are documented in the `transaction` description of `candidate.create` and the
  `patch` description of `edit.preview`/`edit.apply`: `replace_motif`, `revise_chord`, `regenerate_phrase`, `adjust_track`
  (a test keeps the text equal to the operations the loader accepts).
- `song.export` (song-workspace servers, score.read) returns an approved candidate as canonical MGL text and a Standard MIDI
  File (base64, SHA-256 of each) in the result. It is refused (`mcp.song.not_approved`, nothing returned) until the person's
  `approval` version with the candidate's content exists; only the person approves, in the studio. Muted parts of the candidate
  are named in `muted_parts`, as for `export.midi` (MG-4292). The tool writes no file.

Journey (CTest `core.mcp_authoring_standalone`): `song.read` -> `mgl.compile_candidate` -> `song.export` (refused, not approved)
-> the person approves in the studio (simulated through the service API in the test, and labelled so) -> `song.export` (blob):
four MCP calls, no path argument. On the plain session server, a compiled or refined candidate leaves the session as content
only through `export.midi`, under the export grant the person gives at launch.

### Usability (MG-627)

Additive output fields and opt-in inputs (research EP-19, MCP trial P4-P8, P10-P12); existing fields keep their names and
meaning.

- Section activity map: `score.summary` tracks carry `index` (0-based, as gate `track_index`), `id` (stable, as gate
  `track_id`) and `active_sections` (sections with a note onset of the track); `score.sections` items carry `active_tracks`.
- `metrics.styles` (catalog.read) lists every style `evaluate.metrics` accepts, with calibrated/advisory counts and the
  degenerate calibrated bands; an unknown style refusal names the tool.
- `evaluate.diagnose` slices carry `track_name`; `track` is the 0-based score.summary index (-1 for bar/phrase slices).
- `evaluate.metrics` scope: `track` (name) and `section` or `from_bar`/`to_bar` (1-based score bars, as `score.notes`) measure
  only those notes; the result's `scope` states it (`mcp.evaluate.unknown_track`, `mcp.evaluate.unknown_section`,
  `mcp.evaluate.scope` refusals). `compact: true` keeps id, value, confidence, unknown and the fit only (less than half the size).
- `evolve.search`: genome entries name their region; refused individuals carry `rejected_gene`; `mcp.evolve.no_candidate`
  names `code xN [gene i TRACK region]`; `compact: true` returns no lineage (`individuals_omitted`).
- Objective labels: `evolve.rank` values and `evolve.search` objectives carry `score` (0..1 satisfaction; `value` is the same
  number, kept) and `metric_value`; `evaluate.compare` objectives carry `a_score`/`b_score` (= `a`/`b`) and `a_value`/`b_value`.
- `score.harmony` derives a roman numeral the score does not store from the key in force (degree and quality, b/# for
  chromatic roots, no inversions) and says so in `roman_source` (`score`, `derived`, `none`).
- Degenerate calibrated bands: when a style's calibration values have no spread (10th = 90th percentile) the band collapses to
  width <= 0.04 (for example `harmony.cadence_strength` and `melody.leap_recovery` 0..0.02 for `pop_rock`). Such a band is
  reported with `band_degenerate: true` and the fit is read from the advisory range (`fit_source: advisory`). `metrics.styles`
  lists the ids of these bands for each style.

Journey (CTest `core.mcp_usability_standalone`, a scripted primed agent: a fixed call sequence, not a model):
`workspace.open_session`, `workspace.list_projects`, `workspace.open_project` (corpus `rock_iron_road`), `score.summary`
(LEAD plays in SOLO and CHORUS_C), `evaluate.metrics` (LEAD scope, `pop_rock`, compact: `melody.stepwise_ratio` 0.406 below
the band 0.458..0.783), `evolve.search` (LEAD in those sections, target objective on the band, require_gate, compact),
`evaluate.metrics` on the candidate (0.491, within) and `evaluate.gate` on the candidate (passed): 8 calls, none failed.
Symbolic metric movement only; no listening and no quality judgement.

### Registering the server (MG-198)

See [host-configuration.md](#reference-registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop): install a copy outside the build tree, then
`midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop|all [--root DIR]... [--grant CAP]...` prints the
`claude mcp add` command, the `.mcp.json` document and the Claude Desktop `claude_desktop_config.json` document (absolute paths,
Windows quoting) and the host-side tool names (`mcp__midigenesis__<tool>` with dots replaced by underscores) for allow-lists.
Claude Code registration was observed with a real client (row 11); Claude Desktop is documented only (row 12).

### Updating this pin

Re-fetch P1..P15, compare with the facts above, then change the constant, this file, the oracle fixture and the matrix in
one commit; tests fail if the documented list and the constant diverge.
