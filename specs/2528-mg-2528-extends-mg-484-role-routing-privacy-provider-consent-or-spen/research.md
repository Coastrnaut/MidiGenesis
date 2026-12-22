# Research: MG-2528

- R1 Summary source: `ai::StructuredRequest` (include/midigenesis/ai/provider.h: system, messages with toolCalls/
  toolResults, tools, maxTokens, reasoning, response format). Decision: a fixed field list; tool names only from
  `tools[].name`. Alternative: hashing the body (rejected: not readable by a person).
- R2 Call log: `RoutedDispatcher::records()` is the per-session provider call log of MG-484. Decision: a suggestion is
  one extra `DispatchRecord` with `suggestion` set and `sent=false`. Alternative: a separate log (rejected: two logs).
- R3 Remote profile presence: `ProviderProfileRegistry` profiles of a non-local, non-offline kind. The suggestion names
  the profile id only.
- R4 Low reasoning: already the plan default (`kDefaultPlanReasoning`, llm_song_plan.cpp:436) and the local adapter maps
  it to `reasoning_effort` (src/qt/llm.cpp:547). The gap is that no test proves the routed path keeps it; the dispatcher
  sets only `req.model` today. Decision: assert both halves; planted fault: dispatcher clears `req.reasoning`.
- R5 Kept request: `dispatch()` takes the request by value; return it in `DispatchResult::keptRequest` with a SHA-256
  digest `sha256Hex` (include/midigenesis/core/project.h) of its canonical JSON, only on `routing.profile_unavailable`.
- R6 Hint classes: availability reasons are free text from callers; map known phrases ("not running", "not configured",
  "consent declined") case-insensitively, else "other".
- Planted faults: P1 summary includes system text; P2 suggestion added before the local dispatch or after success; P3
  dispatcher clears reasoning; P4 kept request dropped (MG-484 state); P5 hint added on `routing.profile_missing`.

- Re-check under the plan Skill call (2026-12-22): every file named was opened; the local body half of ac03 extends
  `tests/qt/test_sent_effort_adapters.cpp` (existing mock-transport body test), not a new file.
