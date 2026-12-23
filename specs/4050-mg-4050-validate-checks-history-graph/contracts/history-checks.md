# Contract: history checks on the command line
- validate: extra `problem: history: <code> <subject>: <detail>` lines; JSON `problems[]` entries the same text; exit 5 with any.
- health: the same lines under `integrity problems`; `can save no`; exit 5.
- writing commands (command, import --into, reimport, reference --add, compose --into, merge/promote --apply): refused
  before any write: `ws.health.corrupt: ...; first problem: history: <code> <subject>; N problem(s) in all. The song still
  opens read-only ...; export an intact version, or restore a backup ...`. Exit as the existing guard refusal.
- No change for songs without findings.
