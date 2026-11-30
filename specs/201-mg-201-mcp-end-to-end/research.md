# Research: MG-201 MCP end-to-end

## R1 - Host behaviour to imitate (S124, accessed 2026-11-30)

- Claude Code starts stdio servers as child processes, keeps stdin open and exchanges one JSON-RPC message per line; on Windows it
  closes stdin and ends the process tree 300 ms later. Decision: the scripted host keeps stdin open, waits for each reply, then
  closes stdin and requires exit 0 within 10 s (the server exits at end of input immediately).
- Tool names reach the model as `mcp__midigenesis__<tool with _>` (observed); the recipe's allow-list uses that form.

## R2 - Claude Desktop (S125, accessed 2026-11-30)

- Configuration file and restart steps as in host-configuration.md; no handshake observed here, so the Desktop recipe is labelled
  documented only.

## R3 - Evidence separation

- Decision: scripted evidence = CTest + transcript in `automated-session/`; real evidence = owner's Claude Code session in
  `real-client-session/` (unchanged, hash recorded and checked).
- Alternatives: replaying the real session's tool calls as a golden - rejected: model wording and project content vary; the
  scripted host is the deterministic proof, the real session the interoperability proof.

## R4 - Offline proof

- The server contains no socket or HTTP code (threat_check surface scan), the test uses only a local process and a temp
  directory, and the core-only preset (no Qt, no network libraries) runs the core check.
