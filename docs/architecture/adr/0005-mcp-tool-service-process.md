# ADR 0005: The MCP tool service is a separate process without GUI

## Status
Accepted (2026-11-30, MG-143)

## Context
Claude Desktop/Code connect to MidiGenesis tools over MCP stdio (MG-182..201). A GUI dependency would make the server heavy and risky; a listening socket would widen the attack surface.

## Decision
`midigenesis_mcp` is a separate executable linking the core and, where needed, the service layer; it never links the studio or Qt Widgets/Gui and opens no listening socket by default.

## Consequences
The tool service runs headless and can be sandboxed; GUI-only features are not exposed as tools.

## Rules
- toolservice-no-studio
- toolservice-links-no-studio
