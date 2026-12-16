# MG-3600 · Session counters for role tools

Scoped 2026-12-15 on codex/mg-3600 under the engineering handover, STEER.md f58d4b2af item 4. Offline instrumentation only.

A session reviewer needs to distinguish capabilities offered, work performed and edits proposed. A large tool menu says nothing about how often the model used it.

- FR-1. Record the largest tool menu offered to a role loop, executed tool handlers, provider turns including replay, the replay subset, and changes staged by proposal tools. Count each once at its source. Never infer totals from log prose.
- FR-2. Include the same counters in coordinator usage and the orchestration run record. Preserve provider_calls and accepted and dropped proposal accounting. Include zeroes for a session without a provider. Log no new content.
- FR-3. Keep limits, provider selection, approvals and the score unchanged. Live measurement, suggested defaults and provider calls are outside scope.

## Acceptance

1. A scripted review containing an inspection and a proposal distinguishes two invocations from three provider turns and one staged tool proposal. A repeated JSON read changes nothing.
2. A provider without tools reports zero invocations. An offline session reports zero turns. A resumed session distinguishes recorded turns from new sends.
3. The run record uses the same serializer as session usage. Existing role, fallback, approval and budget tests still pass.
