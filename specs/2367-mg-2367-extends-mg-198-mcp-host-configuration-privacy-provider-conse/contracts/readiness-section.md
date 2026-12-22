# Contract: connection readiness section (MG-2367)

Appended to the stdout text of an accepted `midigenesis_mcp --print-config ...` request, after the tool-name list:

```text

// Connection readiness (4 steps; this generator cannot see the host, so the handshake is never marked ready):
// 1. install a copy outside the build tree [ready|action needed]: <action>
// 2. register with the host [to do by you]: <host action>
// 3. restart or reload the host [to do by you]: <host action>
// 4. confirm the handshake [not observed]: <how to confirm>
```

- Install `[action needed]` action names `docs/mcp/README.md` step "Install a copy outside the build tree".
- Host actions: claude-code / mcp-json name Claude Code (`claude mcp add` or `.mcp.json`, then a new session; confirm with
  `claude mcp list`); claude-desktop names the Desktop config merge and a full restart (confirm: the server's tools appear);
  `all` names both.
- Refusals: unchanged (exit 2, empty stdout). Text before the section: unchanged. stderr warnings: unchanged.
- API: `std::vector<ReadinessStep> connectionReadiness(const HostConfigRequest&)` and
  `std::string renderReadiness(const std::vector<ReadinessStep>&)` in `include/midigenesis/mcp/host_config.h`.
