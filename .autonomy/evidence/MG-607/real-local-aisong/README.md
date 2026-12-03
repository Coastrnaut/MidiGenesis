# MG-607 real AI song run: local Qwen (2026-12-03)

- Provider: LM Studio on loopback, `qwen/qwen3.8-27b` (66048-token context, reasoning). No charge.
- Attempt 1 (`attempt1-truncated-result.json`, harness at 86fc12e1): the plan request was cut off. The harness sent a
  fixed 4096-token plan limit, and the model used 4021 of them on hidden reasoning (`response.truncated`). The studio
  itself passes its derived limit, so this was a harness mismatch. It was fixed in ccabbc1d (the plan uses the studio's
  derived limit: local reasoning model 32768, Claude 8192).
- Attempt 2 (`result.json`, `wire.jsonl`, `checkpoint.jsonl`, harness at ccabbc1d): every step passed.
  - Plan proposed by the model: 6905 output tokens, 6625 of them reasoning.
  - Adopted, then a guided session with the 32-call budget shared fairly: 9 role calls over 6 roles.
  - 2 proposals staged, both approved and applied. 30 bars and 30 chords committed.
  - 10 requests dispatched, 10 results, 0 uncertain, 0 resent.
- Observation: Qwen returned no tool calls in this run (`tool_calls_in_answers: 0`); the roles answered in a single
  turn. Whether tools help Qwen is measured separately (MG-375); nothing is claimed here.
