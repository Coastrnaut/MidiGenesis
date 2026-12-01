# Research: MG-331 MCP bridge

Sources: S525 (MCP 2026-07-28 Server Tools), S076 (MCP security best practices, registered with MG-196). Note:
docs/round3/research/mg-331-mcp-bridge.md.

- Decision: the assistant can read and propose candidates only; approval stays in the studio. Rationale: S525 - a human
  should be able to deny tool invocations and confirm operations; ADR R3-0001 - approval remains user-only. Alternative:
  an approve tool behind a grant (rejected: the assistant could approve its own work).
- Decision: identity is bound by the host, never read from arguments; closed input schemas. Rationale: S525 "Stateful
  Tools" - a handle is a name, not a capability; authorization is checked on every call; MG-322 command contract binds
  the actor. Alternative: trust a caller field (impersonation).
- Decision: candidate writing needs the existing launch grant (candidate.write); reads use score.read. Rationale: S076
  scope minimization; MG-196 policy. Alternative: a new capability (would change the closed capability set and
  catalog documentation).
- Decision: tools live outside the built-in registry and are registered by a host that binds a workspace. Rationale:
  existing stdio server, catalog documentation and tests unchanged (FR-008). Alternative: add to builtinRegistry
  (unbound tools would appear in the default catalog).
