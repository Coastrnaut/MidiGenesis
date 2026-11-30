# Contract: host configuration generator (MG-198)

```text
midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop|all [--name NAME] [--exe ABS_PATH] [--scope local|project|user]
                [--root ABS_DIR]... [--grant candidate.write|export.render]...
```

- Exit 0: configuration on stdout (ASCII), warnings on stderr; nothing is written to any file.
- Exit 2: refusal `midigenesis_mcp: <code>: <message>` on stderr, stdout empty.
- `--exe` defaults to the running executable's absolute path.

Library (`include/midigenesis/mcp/host_config.h`, namespace `mg::mcp`):

- `std::string quoteWindowsArg(std::string_view)`
- `std::string hostToolName(std::string_view server, std::string_view tool)`
- `std::vector<std::string> readOnlyAllowList(const ToolRegistry&, std::string_view server)`
- `bool looksLikeBuildTree(std::string_view path)`
- `Result<HostConfigOutput> renderHostConfig(const HostConfigRequest&, const ToolRegistry&)`

Sections printed for `all`: Claude Code command, `.mcp.json` document, Claude Desktop document, host tool names and allow-list,
install note. Each JSON document is printed alone between marker comment lines so it can be copied whole.
