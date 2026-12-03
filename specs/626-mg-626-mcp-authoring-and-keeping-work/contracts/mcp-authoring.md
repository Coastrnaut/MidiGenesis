# Contract: MCP authoring tools (MG-626)

## mgl.compile_candidate (built-in; caps candidate.write, score.read; CandidateWrite)
Input (closed): `source` (1..262144 chars, MGL text or JSON, required), `seed` (integer 1..2^31-1, default 1),
`session_id`, `project_id` (session target), `base_revision` (`w1-<seq>-<64 hex>`, song target), `reason` (1..500).
Exactly one target: session_id or base_revision, else `mcp.compile.target`. project_id requires session_id.
Session output: `target:"session"`, `candidate_id`, `project_id`, `base_revision`, `revision`, `notes`, `tracks`,
`sections`, `session_project` (bool), `warnings` (count of compiler warnings), `project_changed:false`.
Song output: `target:"song"`, `candidate_revision`, `candidate_hash`, `candidate_branch`, `origin_branch`,
`base_revision`, `approval:"pending"`, `note`.
Errors: `mcp.compile.target`, `mcp.compile.invalid` (first error diagnostic code, line, message),
`mcp.compile.locked`, `mcp.workspace.*` (unknown session/project, not open, limits), `mcp.song.unavailable`,
`ws.service.stale|locked|not_permitted|read_only`. Any error stores nothing.

## evolve.refine_keep (built-in; caps candidate.write, score.read; CandidateWrite)
Input: identical to `evolve.refine`. Output: the `evolve.refine` report plus `candidate_id`, `candidate_revision`,
`replay`. Refused with nothing stored when the run changes nothing (`mcp.evolve.no_change`) or locks would break.

## Documented transaction operations
`replace_motif` {theme, motif[], rhythm[]?, intervals?}; `revise_chord` {harmony, bar, chords[]};
`regenerate_phrase` {track, section? | from,to?, seed?}; `adjust_track` {track, program?, channel?, engine?, mute?,
transpose?, velocity_offset?}. Envelope `{"mgl_patch":1,"base_revision":"r1-...","ops":[{"op":...}]}`.
Test: every documented op name loads; an undocumented name is refused.

## song.export (song hosts only; caps score.read; ReadOnly)
Input (closed): `candidate_revision` (rev id), `candidate_hash` (64 hex). Output: `approved_revision`,
`candidate_revision`, `mgl` (text, may be empty), `mgl_sha256`, `midi_base64`, `midi_bytes`, `midi_sha256`,
`written_to_disk:false`. Errors: `mcp.song.not_approved` (nothing returned), `ws.promote.*`/`ws.workbench.hash`
(not an assistant candidate or hash mismatch), `mcp.export.too_large`.
