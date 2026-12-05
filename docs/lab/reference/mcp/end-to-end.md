# MCP end-to-end: compose, analyze, revise and export through the server

Feature MG-201. Host setup: [host-configuration.md](../../../mcp/host-configuration.md). Protocol and bounds: [protocol.md](protocol.md).

## Two kinds of evidence, kept apart

| Kind | What it proves | Where | How often |
|---|---|---|---|
| Scripted protocol client (no model) | The server side of a full session works: a host process keeps stdin open and drives compose, analyze, revise and export steps in the legacy era (2025-11-25, after `initialize`) and then in the modern era (2026-07-28, per-request metadata) on the same process; the server answers each request in turn, exports are returned as content, the workspace is unchanged, stdout carries only JSON-RPC, and the server exits 0 at end of input | CTest `mcp.end_to_end` (`tests/scripts/mcp_end_to_end.py`); transcript of the gate run: `.autonomy/evidence/MG-201/automated-session/transcript.json` | every build (when Python 3.10+ is available, like `mcp.stdio_interactive`) |
| Real Claude client | A real host connects to the installed server, sees the tools with host-side names, and a model calls them | `.autonomy/evidence/MG-201/real-client-session/claude-code-session.json`: Claude Code 2.1.312, headless, 2026-11-30, run by the owner with his signed-in account; six read-only tools (open session, list projects, open project, score summary, metrics catalog, close session) | once, by the owner; repeat with the recipe below |

The real-client file is never edited by tooling. Its SHA-256 (computed with carriage returns removed) is
`d322560ca85d63383c71ed2d26d5446a1dda406c189e7856e1a340caa528bf13`; `core.mcp_standalone` (MG-201 step) fails if it changes.

Claude Desktop: no session was observed in this project; the Desktop recipe below is **documented only** (official page S125).

## The scripted session (CTest `mcp.end_to_end`)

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

## Manual recipe: Claude Code (observed host)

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

## Manual recipe: Claude Desktop (documented only)

1. `midigenesis_mcp --print-config claude-desktop --root <dir> --grant candidate.write --grant export.render`; merge the printed
   entry into `%APPDATA%\Claude\claude_desktop_config.json` (Settings > Developer > Edit Config), fully quit and restart Desktop.
2. In a conversation, ask for the same steps as above; Desktop asks for approval of each tool call.
3. Server stderr is in `%APPDATA%\Claude\logs\mcp-server-midigenesis.log`. Record the outcome as new evidence; until then no
   Desktop claim is made.
