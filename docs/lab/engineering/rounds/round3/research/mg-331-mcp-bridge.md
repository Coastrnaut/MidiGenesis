# MG-331 MCP bridge: research notes

Round 3 research note (one file per feature). Source S525 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-11-30 as a read-only page fetch. The MCP security best
practices page of the same revision is already registered as S076 (MG-196) and was re-read on 2026-11-30 for this
feature (sections "Local MCP Server Compromise", "Scope Minimization"). Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S525 | MCP specification 2026-07-28, Server Tools | User Interaction Model; Stateful Tools; Security Considerations | Tools are model-controlled, so a human should be able to deny invocations; a handle is a name, not a capability, and authorization is checked on every call; servers must validate inputs, enforce access control, rate limit and sanitize outputs. | The assistant reads the song and submits candidates only; identity comes from the host binding, never from arguments; every proposal is re-validated by the workspace (token, locks, agent rules); only the person approves in the studio. | An approve/commit tool for assistants (removes the human from the loop); trusting a caller-supplied actor (impersonation); passing paths or database text (direct storage access). | `core.mcp_song_workspace_standalone` |
| S076 | MCP security best practices (2026-07-28) | Local MCP Server Compromise; Scope Minimization | Local servers should limit access (stdio, restricted file system); grant minimal scopes and elevate only when needed, with per-operation audit. | Default grants read only; candidate writing requires the existing launch grant; the audit records each call without arguments. | Granting every capability up front. | permission denial case in the same check |

Code inspection (repository): `ws::executeCommand` binds the caller from the host (`hostActor(Host::Mcp)` = agent) and
ignores payload identity fields; the service refuses agent commits to main, approvals and lock changes;
`scripts/workspace_access_check.py` forbids database access in `src/mcp`. Limitations: automated protocol-level tests
with an in-memory workspace; no real assistant or external MCP host was used.
