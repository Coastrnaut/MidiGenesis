# Contract: MG-194 transactional edit tools

All tools: closed input schemas; ids are opaque (`s_`, `p_`, `c_` + 32 hex); no path accepted or returned; nothing written to disk;
the user's project is never changed. Refusals are tool results with `isError: true` and text `<code>: <message>`.

| Tool | Class | Capabilities | Input | Output |
|---|---|---|---|---|
| `edit.preview` | read_only | score.read | session_id, project_id, candidate_id?, patch (2..262144) | ok, base_revision, revision (empty when refused), refusal {code, message, op}?, summary |
| `edit.apply` | candidate_write | candidate.write, score.read | session_id, project_id, candidate_id?, patch | candidate_id, parent_candidate_id, base_revision, revision, summary, project_changed=false, approval |
| `edit.undo` | candidate_write | candidate.write | session_id, candidate_id, expected_revision | undone_candidate_id, restored {candidate_id, revision}, project_changed=false |
| `edit.compare` | read_only | score.read | session_id, project_id, from_candidate_id?, to_candidate_id? | from_revision, to_revision, identical, summary |

Rules:

1. Preview runs the engine on a copy; session unchanged; refusal reported as data (`ok: false`), not as a tool error, except for
   unknown ids and malformed patches (tool errors).
2. Apply is all-or-nothing; on refusal no candidate is stored (`mcp.edit.stale_revision`, `mcp.edit.refused`,
   `mcp.edit.bad_patch`, `mcp.workspace.too_many_candidates`).
3. Undo: `expected_revision` must equal the candidate's revision (`mcp.edit.stale_revision`); no candidate may name it as parent
   (`mcp.edit.has_descendants`); returns the parent and its revision (== the removed candidate's base revision).
4. Compare: both states belong to `project_id` (`mcp.edit.project_mismatch` otherwise); absent candidate id = the opened project.
5. `approval` = "the candidate is temporary; applying it to the project is a user action in the MidiGenesis studio".
