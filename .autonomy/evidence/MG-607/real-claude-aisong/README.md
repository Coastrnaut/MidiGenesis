# MG-607 real AI song run: Claude (2026-12-03)

- Provider: Claude API, `claude-opus-5-5` (newest Opus, as the studio selects it), effort medium. The key was passed only
  as a file path; no key text is in these files (scanned).
- Owner approval: "$10 cap" for MG-607 (hard cumulative cap 71.711733 USD; 61.711733 USD spent before this run).
- Result (`result.json`, `wire.jsonl`, `checkpoint.jsonl`, harness at ccabbc1d):
  - The model proposed the plan (1486 output tokens).
  - Adopted, then a guided session with the 32-call budget shared fairly: 22 role calls, 3 to 4 per role over 6 roles,
    6 tool loops. The model used the musical tools: 35 tool calls in its answers.
  - 1 proposal staged, approved and applied. 20 bars committed.
  - 23 requests dispatched, 23 results, 0 uncertain, 0 resent, 0 refused by the cap.
  - Charged 0.529952 USD. The cumulative Claude spend is now about 62.24 USD of the 71.71 USD cap.
- Observations: 2 of the 23 answers stopped at `max_tokens` with 400 output tokens, which is a small per-turn limit on
  those turns. The run still completed. `tool_loops_durable` is 0, because this harness runs the loops in memory.
  These are recorded as they are; no quality claim is made from one run.
