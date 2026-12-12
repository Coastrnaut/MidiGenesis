# Contract: tool loop final turn

- Option off: identical requests, results and transcripts to the branch base.
- Option on, limit N reached: request N+1 = request N's conversation plus the last tool results, `tools` empty, same
  model/system/schema/maxTokens. Exactly one such request. Codes: success, `tool.final_turn_invalid`
  (reasons tool_call|truncated|malformed|refusal), provider failure codes, journal refusal codes.
- Journal: hooks see iteration N+1; replay of a saved answer sends nothing.
