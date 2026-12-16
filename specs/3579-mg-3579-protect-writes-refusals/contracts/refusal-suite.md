# Contract: refusal suite

Test name `core.protect_writes_refusals`; program `protect_writes_refusal_core_check`; pass text
`protect_writes_refusal_check: OK`. On failure: `CHECK failed in <case>: <expression>` on stderr, exit 1.
Cases (in order): direct_writes, stale_variants, altered_hashes, shared_motifs, crossing_notes, cc_bend_leaks, disconnect,
autonomous_resume, runtime_dispatch.

Dispatch (ToolRegistry::call, after the GEN read-only guard, before argument validation): `mcp.tool.generate_writes_song: <name> is a generate tool and may only stage a candidate; nothing was changed` when a generate-class tool declares a project mutation or export; `mcp.tool.host_control_closed: <name> is a host control for the person and is closed to AI roles; nothing was changed` when ToolContext::aiRole is set and the tool is a host control (song.merge, song.promote, edit.undo, candidate.discard, workspace.*, export.*). The handler never runs on either refusal.
