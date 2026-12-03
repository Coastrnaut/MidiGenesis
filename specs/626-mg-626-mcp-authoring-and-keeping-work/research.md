# Research: MCP authoring and keeping work

Evidence: research EP-7 (`docs/lab/engineering-plan.md`), MCP trial P1-P3 (`docs/lab/mcp-trial.md`), song-craft
register row MG-626 (S525 tool confirmation and input validation; S1107 tool-augmented agents, analysis only). No new
sources were needed.

## D1 Approval source
- Decision: the person's `approval` version in the song workspace (studio acceptance of a stored candidate,
  `ws::acceptStoredCandidate`), matched by content hash and authored by the user, after the candidate's sequence.
- Rationale: the only existing human approval path; agents cannot create user-authored versions (service refuses).
- Alternatives: MCP elicitation (server-to-client request mid-call; the stdio server is synchronous - rejected for
  this feature); launch grant only (not per candidate - kept only for the session blob path); a new approval tool
  (forbidden: approval must be the person's).

## D2 One compile tool with two targets
- Decision: `mgl.compile_candidate` with `session_id`[+`project_id`] or `base_revision`.
- Rationale: the workspace host combines the built-in and song registries; names must be unique.
- Alternatives: `song.compile_candidate` (deviates from the research name), registering only in one host.

## D3 Keeping refinement results
- Decision: `evolve.refine_keep`, same input, CandidateWrite. `evolve.refine` unchanged (ReadOnly, tested).
- Rationale: honest MCP annotations (readOnlyHint) and the preview/apply pattern of edit.*; refinement is
  deterministic from the seed so the kept state equals the preview's best.
- Alternatives: `keep` flag on refine (would make a read-only tool write), re-encoding refinement as a transaction
  (the MGL patch ops cannot express note-level mutations).

## D4 Session candidates not from transactions
- Decision: `WorkspaceSessions::storeCandidate(session, project, mgl::Project, from, origin, replay)` with the same
  limits and diff as `createCandidate`; `Candidate.origin` in {transaction, mgl_compile, evolve_refine}.
- Rationale: one storage path for limits and ids.

## D5 Session-only projects
- Decision: `createSessionProject(session, name)` adds a `ProjectEntry` with empty `file`, `rootId` "session" and an
  opened empty project; counts against `maxOpenProjects`; vanishes with the session; never listed by file scans.

## D6 Song export capability
- Decision: `score.read`; the approval itself is the consent for that version. Bounded at 180000 MIDI bytes and the
  256 KiB tool result.
- Alternatives: `export.render` (the workspace host has no flag for it; would make approval insufficient).

## D7 Lock audit for session compiles
- Decision: compile with `CompileOptions::base` = opened score (compiler keeps locks), then refuse when
  `orch::lockViolations(base, compiled)` is not empty (`mcp.compile.locked`).
