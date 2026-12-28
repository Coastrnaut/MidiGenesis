# Research: MG-4670

## R1. Refuse, or merge three ways?

- **Decision**: refuse with `ws.service.stale`.
- **Rationale**: matches the service's rule for an old caller token (`src/workspace/service.cpp:607-611`), the studio's
  stale refusal (`src/gui/composer_session.cpp:827-833`) and MG-3757 FR-004 ("against the given base"). No new conflict
  shape is needed in MCP answers.
- **Alternatives**: three-way merge through `ws::runMergeAction` (`src/workspace/merge_action.cpp:298`) as the CLI does
  (`src/cli/studio/studio_proposals.cpp:217`). Rejected for this id: the MCP song has one draft branch and no merge
  parents for a proposal, and conflict answers would be a new public contract. Left as an open owner decision.

## R2. Where to compare?

- **Decision**: in `WorkspaceSessions::commitSong`, against the head read just before the commit.
- **Rationale**: the service has no notion of an MCP proposal; the proposal record lives in the MCP session
  (`src/mcp/workspace.cpp:592-602`). The service still checks the caller's token, so the head read and the commit are
  covered by the same stale rule if the head moves between them (single-threaded session today).
- **Alternatives**: pass the proposal base as the request's base token (ignoring the caller's). Rejected: it would hide a
  wrong caller token and change FR-004 of MG-3757.

## R3. Studio accept paths

- Traced: live approval refuses a moved song (`composer_session.cpp:827-833`) and checks the pending change's own base
  (`:835-844`); a restored approval commits the stored candidate against the proposal's recorded base (`:920-921`). The
  CLI proposals path runs `runMergeAction`. No change needed.
