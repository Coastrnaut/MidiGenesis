# Research: MG-2172

## R1: How is the critique check offered without a project field?
- Decision: make `evaluate.critique_support` a song-bound tool (MG-3601 pattern): the offered schema drops
  `project_id`; the bridge fills it with the bound workspace id; the handler measures facts from the bound song's main head
  when no `facts` and no `session_id` are given and `project_id` equals the bound workspace id.
- Rationale: the model never chooses a project; the MG-747 file-workspace path stays unchanged.
- Alternatives: a separate song-only registry tool (rejected: a second name for the same check); passing facts from the
  role prompt (rejected: the model would have to copy measured facts and could alter them).

## R2: Why does classifyTool need a change?
- Decision: for a song-bound tool, `session_id` and `project_id` that are not required do not make it inadmissible; the
  strict projection already drops optional fields that are not listed, so the model never sees them.
- Alternatives: remove `session_id` from the MG-747 schema (rejected: breaks the stdio MCP contract).

## R3: Which answers get plain-chart conversion?
- Decision: only `chart.*` song-bound tools; the critique answer is returned as the registry produced it.

## R4: Where does the dispatch record live?
- Decision: `Coordinator::toJson()["role_dispatch"]`, from `usage().startedRoles`, `usage().skippedRoles`, the role
  order and the session status; the 20 profiles come from `builtinRoleProfiles()`.
- Alternatives: the run log (rejected: bounded and truncatable, so it cannot guarantee completeness).

## R5: The tool cap
- Decision: keep `kMaxRoleTools = 16`; the critic's set becomes 12 entries.
