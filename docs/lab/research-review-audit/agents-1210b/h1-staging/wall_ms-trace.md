# wall_ms trace at 3190b5597 (research §143)

Verdict: MAPPABLE, with one caveat. Each wire `result` row's wall_ms is one HTTP POST, timed from just before the
adapter call to the complete (non-streamed) body, with no retries, waits, rollover or failover inside it. It also
includes a small amount of per-request client work: DNS, a new TCP+TLS connection, a credential read, and building and parsing the JSON body.

1. Chain position. tests/tools/real_validation.cpp:1343 sets `o.innerGuard` to WireGuard. src/qt/provider_factory.cpp:262-265
   wraps the raw adapter first (`inner{"adapter"}`, :255-258). Only after that come key_ring (:267), consent_gate (:268),
   persistent_budget (:270-278), failover_policy (:279-292), budget (:293-309), privacy (:313), persistent_audit, audit
   and validation (:314-334). So `inner_` is the bare ClaudeMessagesProvider (provider_factory.cpp:49-50). Every wrapper
   listed in the question sits OUTSIDE wall_ms.
2. Outer layers re-enter WireGuard once per attempt. KeyRolloverProvider::send makes "exactly one call; never repeated
   here" (src/ai/key_ring.cpp:616,627). The BudgetedProvider pacing sleep (src/ai/budget.cpp:455) and retry wait (:537)
   happen around `inner_.send` (:523), so outside the timer. Retries are off in any case: maxRateLimitRetries = 0
   (real_validation.cpp:1336; provider_factory.cpp:197-203). A rollover resend or a tool-loop turn therefore gets its own
   dispatch/result pair with its own wall_ms. It is never added into an earlier row.
3. Timer. t0 is taken just before `inner_.send(req)` and ms just after (real_validation.cpp:472-474). The value is written
   as `o["wall_ms"]` (:517). The `s_->wallMs += ms` total (:493) is a run sum, so do not use it as latency.
4. Adapter, one request. ClaudeMessagesProvider::send (src/qt/claude.cpp:189-310) runs local checks, reads the credential
   (Credential Manager through src/qt/key_ring_vault.cpp:60-66), builds the body (:227) and makes ONE call,
   `guardedPostJson` (:269). It does not loop, retry or run tools. Tool calls are returned to the caller.
5. HTTP, waits for the last byte, no streaming. real_validation.cpp:1296 sets `cc.stream = false`, so there is no onChunk.
   guardedPostJson (src/qt/llm.cpp:276-389) resolves DNS (:290-294) and creates a fresh QNetworkAccessManager, so each
   request opens a new connection. Redirects are never followed (:303). The body is a one-shot upload that is never
   resent (:325). The code waits in `loop.exec()` until `finished` (:369) and then calls `readAll()` (:374).
   So the timer stops after the last response byte.
6. Rows to exclude. Pre-send refusals (consent, missing credential, policy) also write a result row with a near-zero
   wall_ms; they are marked `failed_before_sending` (:524). Timeouts and cancellations end at the abort, not the last
   byte. Keep only ok rows, or HTTP-status rows that are not failed_before_sending.

Caveat for the write-up: wall_ms is client-side end-to-end time for one request. It includes connection setup and
light local serialisation (milliseconds), not server time alone and not time to first token.
Other fields named wall_ms (real_validation.cpp:2102, :2579, :2943, :4493) are song-, window- or run-level summaries
that cover many requests and local work. They are NOT mappable to latency. Use only wire.jsonl `event:"result"` rows.
