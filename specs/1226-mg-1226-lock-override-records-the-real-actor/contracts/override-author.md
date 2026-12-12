# Contract: override author and caller driver

- `classifyCliDriver(bool stdinIsTerminal, env)`: AgentSession when any of `MIDIGENESIS_AGENT_SESSION`, `CLAUDECODE`,
  `CODEX_SANDBOX` is set, non-empty and not `0`; else Person when `stdinIsTerminal`; else Script.
- `detectedCliDriver()`: the classification of this process (probed once).
- Hosts: every `Actor::cli(...)` built by the studio command family and midigenesis_ws passes `detectedCliDriver()`;
  `hostActor(Host::Cli)` does the same.
- Commit: a non-interactive caller that clears a lock needs `lockOverride` (else `ws.service.lock_override_required`,
  nothing stored); the version author is `lockOverrideAuthor(driver)`.
- Read: `revisionMetadata` accepts `user`, `system`, `agent:<role>` and the three override authors (author type User).
- Unchanged: `ws.service.not_permitted` for agents and system; `ws.service.lock_change_content` for a `lock_change`
  that edits content.
