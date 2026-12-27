# Research: MG-4150

- Decision: pass `--branch` (already parsed by the studio as params.branch) to `mcp::buildRoleClientTools(..., binding)`.
  Rationale: the library does the reading and the guard (MG-1955, tested by mcp.role_tools_draft_snapshot). Alternative: a second
  read path in the command; rejected (two rules for one thing).
- Decision: `read` from `RoleToolRun::boundBranch` and `readRevision`, set when the tools are built. Rationale: it is the version
  the tools read. Alternative: re-reading the branch after the run; rejected (can differ when the draft changed).
- Decision: `read_from` on events from the transcript's tool results (by tool-use id). Rationale: the result text is what the role
  saw. Alternative: a new field on the loop's events; rejected (touches the tool loop, owned elsewhere).
- Decision: `mcp.roletools.branch` becomes `studio.usage.role_branch` (exit 2). Rationale: a wrong option is a usage error;
  the old mapping would have been `studio.validation.role_tools` (exit 5). Nothing is sent: the tools are built before the loop.
- Decision: the draft note is not a refusal (spec Clarifications).
