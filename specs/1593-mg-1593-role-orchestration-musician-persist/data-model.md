# Data model: MG-1593

- StartParams.toolTurns: int, 2..8 when tools on; equal to 4 when tools off.
- Resume record params: + `tool_turns` (int); absent -> 4.
- Run log: one note "arm: tool use, up to N turns per role" or "arm: tools off (no tool definitions, one turn per role)".
