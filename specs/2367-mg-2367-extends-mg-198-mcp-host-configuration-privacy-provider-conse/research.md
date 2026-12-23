# Research: MG-2367

## R1 What is the "connection diagnostics" surface?
- Decision: the `--print-config` output of MG-198.
- Rationale: it is the only connection-setup output of the MCP server; it already warns about build-tree paths on stderr.
- Alternatives: a new `--doctor` flag that probes the host (rejected: would start processes and could claim a handshake it
  cannot see); a studio panel (rejected: the MCP server is Qt-free and used without the studio).

## R2 How is the install state decided?
- Decision: reuse `looksLikeBuildTree` (MG-198, path text only).
- Rationale: no file-system probe, same rule as the existing warning, deterministic in tests.
- Alternatives: check the file exists (rejected: I/O, and the path may be for another machine).

## R3 Can the handshake ever be "ready"?
- Decision: no; always `not observed` with the person's confirmation step.
- Rationale: MG-198 acceptance "no claim without observed handshake"; the generator never talks to a host.

## R4 Where is the test registered?
- Decision: `tests/privacy_provider_r7.cmake` (this group's file), source in `tests/mcp/`.
- Rationale: keeps tests/mcp/CMakeLists.txt (MCP tools work of slot 3) untouched.
